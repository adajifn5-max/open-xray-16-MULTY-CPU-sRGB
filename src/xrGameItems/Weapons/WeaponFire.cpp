// WeaponFire.cpp: implementation of the CWeapon class.
// function responsible for firing with CWeapon
//////////////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "Weapon.h"
// #include "ParticlesObject.h"
#include "../../xrGameWorld/ParticlesObject.h"
// #include "Entity.h"
#include "../../xrGameplay/Entity.h"
#include "Actor.h"

#include "ActorEffector.h"
// #include "EffectorShot.h"
#include "../EffectorShot.h"

// #include "Level_Bullet_Manager.h"
#include "../../xrGameWorld/Level_Bullet_Manager.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../../xrGameNPC/ai_stalker.h"
// #include "xrGameAI/Monsters/ai_stalker_space.h"
#include "../../xrGameNPC/ai_stalker_space.h"
#include "xrGameAI/Memory/memory_manager.h"
#include "xrGameAI/Memory/enemy_manager.h"
#include "xrGameAI/Combat/object_handler_planner.h"
#include "OnlineCombatStandard.h"
// #include "xrGameAI/Monsters/base_monster.h"
#include "../../xrGameMonsters/base_monster.h"
#include "xrGameAI/Memory/visual_memory_manager.h"

// #include "game_cl_mp.h"
#include "../../xrGameNetwork/game_cl_mp.h"

// #define FLAME_TIME 0.05f

float _nrand(float sigma)
{
#define ONE_OVER_SIGMA_EXP (1.0f / 0.7975f)

    if (sigma == 0)
        return 0;

    float y;
    do
    {
        y = -logf(Random.randF());
    } while (Random.randF() > expf(-_sqr(y - 1.0f) * 0.5f));
    if (rand() & 0x1)
        return y * sigma * ONE_OVER_SIGMA_EXP;
    else
        return -y * sigma * ONE_OVER_SIGMA_EXP;
}

void random_dir(Fvector& tgt_dir, const Fvector& src_dir, float dispersion)
{
    float sigma = dispersion / 3.f;
    float alpha = clampr(_nrand(sigma), -dispersion, dispersion);
    float theta = Random.randF(0, PI);
    float r = tan(alpha);
    Fvector U, V, T;
    Fvector::generate_orthonormal_basis(src_dir, U, V);
    U.mul(r * _sin(theta));
    V.mul(r * _cos(theta));
    T.add(U, V);
    tgt_dir.add(src_dir, T).normalize();
}

float CWeapon::GetWeaponDeterioration() { return conditionDecreasePerShot; };
void CWeapon::FireTrace(const Fvector& P, const Fvector& D)
{
    VERIFY(m_magazine.size());

    CCartridge& l_cartridge = m_magazine.back();
    //	Msg("ammo - %s", l_cartridge.m_ammoSect.c_str());
    VERIFY(u16(-1) != l_cartridge.bullet_material_idx);
    //-------------------------------------------------------------
    bool is_tracer = m_bHasTracers && !!l_cartridge.m_flags.test(CCartridge::cfTracer);
    if (is_tracer && !IsGameTypeSingle())
        is_tracer = is_tracer /*&& (m_magazine.size() % 3 == 0)*/ && !IsSilencerAttached();

    l_cartridge.m_flags.set(CCartridge::cfTracer, is_tracer);
    if (m_u8TracerColorID != u8(-1))
        l_cartridge.param_s.u8ColorID = m_u8TracerColorID;
    //-------------------------------------------------------------
    //повысить изношенность оружия с учетом влияния конкретного патрона
    //	float Deterioration = GetWeaponDeterioration();
    //	Msg("Deterioration = %f", Deterioration);
    ChangeCondition(-GetWeaponDeterioration() * l_cartridge.param_s.impair);

    float fire_disp = 0.f;
    CActor* tmp_actor = NULL;
    if (!IsGameTypeSingle())
    {
        tmp_actor = smart_cast<CActor*>(Level().CurrentControlEntity());
        if (tmp_actor)
        {
            CEntity::SEntityState state;
            tmp_actor->g_State(state);
            if (m_first_bullet_controller.is_bullet_first(state.fVelocity))
            {
                fire_disp = m_first_bullet_controller.get_fire_dispertion();
                m_first_bullet_controller.make_shot();
            }
        }
    }
    if (fsimilar(fire_disp, 0.f))
    {
        // CActor* tmp_actor = smart_cast<CActor*>(Level().CurrentControlEntity());
        if (H_Parent() && (H_Parent() == tmp_actor))
        {
            fire_disp = tmp_actor->GetFireDispertion();
        }
        else
        {
            fire_disp = GetFireDispersion(true);
        }
    }

    bool SendHit = SendHitAllowed(H_Parent());
    //выстерлить пулю (с учетом возможной стрельбы дробью)
    // Actual hit recipient decides which channel is allowed, even in mixed battles.
    // Keep the original projectile for actor hits and the common one for non-actor hits.
    const auto& standard = OnlineCombat::profile();
    auto* shooter = (IsGameTypeSingle() && standard.enabled && SendHit)
        ? smart_cast<CAI_Stalker*>(H_Parent()) : nullptr;
    const auto* enemy = shooter ? shooter->memory().enemy().selected() : nullptr;
    const auto weapon_type = shooter && m_ef_weapon_type != u32(-1)
        ? StalkerSpace::convert_weapon_type(m_ef_weapon_type) : StalkerSpace::WeaponTypes::Unknown;
    using StalkerSpace::WeaponTypes;
    const bool firearm = weapon_type == WeaponTypes::Pistol || weapon_type == WeaponTypes::Shotgun ||
        weapon_type == WeaponTypes::SubmashineGun || weapon_type == WeaponTypes::MashineGun ||
        weapon_type == WeaponTypes::SniperRifle;
    const bool gauss = firearm && (!xr_strcmp(cNameSect().c_str(), "wpn_gauss") ||
        !xr_strcmp(cNameSect().c_str(), "pri_a17_gauss_rifle") ||
        l_cartridge.m_flags.test(CCartridge::cfMagneticBeam) ||
        !xr_strcmp(l_cartridge.m_ammoSect.c_str(), "ammo_gauss") ||
        !xr_strcmp(l_cartridge.m_ammoSect.c_str(), "ammo_gauss_cardan"));
    const bool normalize = firearm && !gauss && shooter && shooter->g_Alive();

    if (normalize)
    {
        // One standardized projectile per consumed cartridge, never per pellet.
        CCartridge original = l_cartridge;
        original.npc_combat_shot = ENpcCombatShot::Original;
        for (int i = 0; i < l_cartridge.param_s.buckShot; ++i)
            FireBullet(P, D, fire_disp, original, H_Parent()->ID(), ID(), SendHit, iAmmoElapsed);

        CCartridge common = l_cartridge;
        common.npc_combat_shot = ENpcCombatShot::Standard;
        common.param_s.kHit = 1.f;
        common.param_s.kImpulse = 1.f;
        common.param_s.kDist = 1.f;
        common.param_s.kDisp = 1.f;
        common.param_s.kAP = standard.ap;
        common.param_s.kPierce = standard.ap;
        common.param_s.kAirRes = standard.air;
        common.param_s.buckShot = 1;
        common.m_flags.set(CCartridge::cfTracer | CCartridge::cfRicochet |
            CCartridge::cfExplosive | CCartridge::cfMagneticBeam | CCartridge::cf4to1Tracer, false);

        // Estimate sustained firing cycle, not time since previous shot:
        // waiting in cover or searching must not accumulate damage credit.
        const int magazine = _max(1, GetAmmoMagSize());
        float reload = standard.reload_rifle;
        if (weapon_type == WeaponTypes::Pistol)
            reload = standard.reload_pistol;
        else if (weapon_type == WeaponTypes::Shotgun)
            reload = standard.reload_shotgun;
        else if (weapon_type == WeaponTypes::MashineGun)
            reload = standard.reload_machinegun;
        const float actual_period = _max(0.001f, fOneShotTime) +
            shooter->planner().npc_combat_queue_pause(magazine) + reload / float(magazine);
        float factor;
        const float power = OnlineCombat::attack_power(actual_period, factor);

//      //  Fvector aim_pos, aim_dir, common_dir;
//      //  shooter->fire_params_impl(this, aim_pos, aim_dir, false);
//     //   random_dir(common_dir, aim_dir, deg2rad(standard.dispersion));
//
//        Fvector aim_pos, aim_dir, common_dir;
//shooter->fire_params_impl(this, aim_pos, aim_dir, false);
//
//// Predictive AIM against moving monsters.
//const auto* monster = smart_cast<const CBaseMonster*>(enemy);
//
//if (monster && monster->g_Alive() &&
//    shooter->memory().visual().visible_now(monster))
//{
//    Fvector velocity;
//    velocity.set(0.f, 0.f, 0.f);
//
//    const_cast<CBaseMonster*>(monster)->PHGetLinearVell(velocity);
//
//    if (velocity.square_magnitude() >= 4.f)
//    {
//        Fvector center, direct;
//        monster->Center(center);
//
//        direct.sub(center, P);
//        const float distance = direct.magnitude();
//
//        if (distance > EPS_L)
//        {
//            direct.div(distance);
//
//            // Do not snap to targets outside the aiming sector.
//            if (direct.dotproduct(aim_dir) >= 0.98480775f)
//            {
//                const float flight_time =
//                    _min(distance / standard.speed, 0.35f);
//
//                Fvector predicted;
//                predicted.mad(center, velocity, flight_time * 0.65f);
//
//                Fvector corrected;
//                corrected.sub(predicted, P);
//
//                if (corrected.square_magnitude() > EPS_L)
//                    aim_dir.set(corrected).normalize();
//            }
//        }
//    }
//}
//
//random_dir(common_dir, aim_dir, deg2rad(standard.dispersion));

         Fvector aim_pos = P;
        Fvector aim_dir = D;
        Fvector common_dir;

        shooter->fire_params_impl(
            this, aim_pos, aim_dir, false);

        aim_dir.normalize_safe();

        float aim_distance = -1.f;
        float aim_error = -1.f;
        float target_speed = -1.f;

        const float origin_delta =
            P.distance_to(aim_pos);

        const char* aim_mode = "head";

        if (enemy && enemy->g_Alive() &&
            !smart_cast<const CActor*>(enemy) &&
            shooter->memory().visual().visible_right_now(enemy))
        {
            Fvector center, direct;
            enemy->Center(center);

            direct.sub(center, aim_pos);

            const float distance = direct.magnitude();
            aim_distance = distance;

            if (distance > EPS_L)
            {
                direct.div(distance);

                const float alignment = clampr(
                    direct.dotproduct(aim_dir),
                    -1.f, 1.f);

                aim_error =
                    acosf(alignment) * (180.f / PI);

                // Maximum correction angle: 45 degrees.
                if (alignment >= 0.70710678f)
                {
                    // Base AIM for humans and monsters.
                    aim_dir.set(direct);
                    aim_mode = "center";

                    const auto* monster =
                        smart_cast<const CBaseMonster*>(enemy);

                    if (monster && standard.speed > EPS_L)
                    {
                        Fvector velocity;
                        velocity.set(0.f, 0.f, 0.f);

                        const_cast<CBaseMonster*>(monster)
                            ->PHGetLinearVell(velocity);

                        target_speed = velocity.magnitude();

                        const float flight_time =
                            _min(distance / standard.speed, 0.35f);

                        Fvector predicted;
                        predicted.mad(
                            center, velocity, flight_time * 0.65f);

                        Fvector corrected;
                        corrected.sub(predicted, aim_pos);

                        if (corrected.square_magnitude() > EPS_L)
                        {
                            aim_dir.set(corrected).normalize();
                            aim_mode = "predict";
                        }
                    }
                }
                else
                {
                    aim_mode = "sector_reject";
                }
            }
        }

        /*random_dir(
            common_dir, aim_dir,
            deg2rad(standard.dispersion));*/

//        float dispersion = deg2rad(standard.dispersion);
//
//if (aim_distance > EPS_L && aim_distance < 20.f)
//{
//    constexpr float spread_radius = 0.55f; // aim correction
//
//    const float close_dispersion = atan2f(
//        spread_radius,
//        _max(aim_distance, 1.f));
//
//    const float weight = clampr(
//        (20.f - aim_distance) / 5.f,
//        0.f, 1.f);
//
//    dispersion +=
//        (_max(dispersion, close_dispersion) - dispersion)
//        * weight;
//}
//
//random_dir(common_dir, aim_dir, dispersion);

        float dispersion = deg2rad(standard.dispersion);

if (aim_distance > EPS_L && aim_distance < 20.f)
{
    float spread_radius = 0.55f;

    const auto* monster =
        smart_cast<const CBaseMonster*>(enemy);

    if (monster && OnlineCombat::eligible(shooter, enemy))
    {
        const float root_distance =
            shooter->Position().distance_to(
                monster->Position());

        constexpr float melee_full_distance = 7.f;
        constexpr float melee_end_distance = 13.f;
        constexpr float melee_spread_radius = 1.20f;

        const float melee_weight = clampr(
            (melee_end_distance - root_distance) /
            (melee_end_distance - melee_full_distance),
            0.f, 1.f);

        spread_radius +=
            (melee_spread_radius - spread_radius)
            * melee_weight;
    }

    const float close_dispersion = atan2f(
        spread_radius,
        _max(aim_distance, 1.f));

    const float weight = clampr(
        (20.f - aim_distance) / 5.f,
        0.f, 1.f);

    dispersion +=
        (_max(dispersion, close_dispersion) - dispersion)
        * weight;
}

random_dir(common_dir, aim_dir, dispersion);

     //   Level().BulletManager().AddBullet(P, common_dir, standard.speed, power,
        Level().BulletManager().AddBullet(aim_pos, common_dir, standard.speed, power,
            standard.impulse * power, H_Parent()->ID(), ID(), ALife::eHitTypeFireWound,
            standard.range, common, 1.f, SendHit, false, iAmmoElapsed);
        if (standard.log)
            /*Msg("[OC_SHOT] t=%u %s -> %s weapon=%s period=%.3f factor=%.3f power=%.3f",
                Device.dwTimeGlobal, shooter->cName().c_str(), enemy ? enemy->cName().c_str() : "<no enemy>", cNameSect().c_str(),
                actual_period, factor, power);*/
            if (standard.log)
            Msg("[OC_SHOT] t=%u %s -> %s weapon=%s "
                "period=%.3f factor=%.3f power=%.3f "
                "dist=%.2f vel=%.2f error=%.2f "
                "origin=%.3f aim=%s",
                Device.dwTimeGlobal,
                shooter->cName().c_str(),
                enemy ? enemy->cName().c_str() : "<no enemy>",
                cNameSect().c_str(),
                actual_period, factor, power,
                aim_distance, target_speed, aim_error,
                origin_delta, aim_mode);
    }
    else
    {
        for (int i = 0; i < l_cartridge.param_s.buckShot; ++i)
            FireBullet(P, D, fire_disp, l_cartridge, H_Parent()->ID(), ID(), SendHit, iAmmoElapsed);
    }

    StartShotParticles();

    if (m_bLightShotEnabled)
        Light_Start();

    // Ammo
    m_magazine.pop_back();
    --iAmmoElapsed;

    VERIFY((u32)iAmmoElapsed == m_magazine.size());
}

void CWeapon::StopShooting()
{
    //	SetPending			(TRUE);

    //принудительно останавливать зацикленные партиклы
    if (m_pFlameParticles && m_pFlameParticles->IsLooped())
        StopFlameParticles();

    bWorking = false;
}

void CWeapon::FireEnd()
{
    CShootingObject::FireEnd();
    StopShotEffector();
}

void CWeapon::StartFlameParticles2()
{
    CShootingObject::StartParticles(m_pFlameParticles2, m_sFlameParticles2.c_str(), get_LastFP2());
}
void CWeapon::StopFlameParticles2() { CShootingObject::StopParticles(m_pFlameParticles2); }
void CWeapon::UpdateFlameParticles2()
{
    if (m_pFlameParticles2)
        CShootingObject::UpdateParticles(m_pFlameParticles2, get_LastFP2());
}
