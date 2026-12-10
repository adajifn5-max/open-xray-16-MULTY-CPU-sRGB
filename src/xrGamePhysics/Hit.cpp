// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "alife_space.h"
#include "Hit.h"
// #include "OnlineCombatStandard.h"
#include "../xrGame/OnlineCombatStandard.h"
// #include "Actor.h"
#include "../xrGame/Actor.h"
// #include "xrGameAI/Monsters/CustomMonster.h"
#include "../xrGameMonsters/CustomMonster.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../xrGameNPC/ai_stalker.h"

#include "xrCore/Animation/Bone.hpp"
#include "xrMessages.h"
// #include "Level.h"
#include "../xrGameWorld/Level.h"
#include "xrPhysics/MathUtils.h"
#include "xrEngine/xr_object.h"

SHit::SHit(float powerA, Fvector& dirA, IGameObject* whoA, u16 elementA, Fvector p_in_bone_spaceA, float impulseA,
    ALife::EHitType hit_typeA, float armor_piercingA, bool AimBullet) : Time(0), DestID(0), weaponID(0)
{
    power = powerA;
    dir.set(dirA);
    who = whoA;
    if (whoA)
        whoID = whoA->ID();
    else
        whoID = 0;
    boneID = elementA;
    p_in_bone_space.set(p_in_bone_spaceA);
    impulse = impulseA;

    hit_type = hit_typeA;
    armor_piercing = armor_piercingA;
    PACKET_TYPE = 0;
    BulletID = 0;
    SenderID = 0;
    aim_bullet = AimBullet;
    add_wound = true;
}

SHit::SHit() { invalidate(); }
void SHit::invalidate()
{
    Time = 0;
    PACKET_TYPE = 0;
    DestID = 0;

    power = -phInfinity;
    dir.set(-phInfinity, -phInfinity, -phInfinity);
    who = NULL;
    whoID = 0;
    weaponID = 0;

    boneID = BI_NONE;
    p_in_bone_space.set(-phInfinity, -phInfinity, -phInfinity);

    impulse = -phInfinity;
    hit_type = ALife::eHitTypeMax;

    armor_piercing = 0.0f;
    BulletID = 0;
    SenderID = 0;
    aim_bullet = false;
    online_combat_standard = false;
    add_wound = false;
}

bool SHit::is_valide() const { return hit_type != ALife::eHitTypeMax; }
void SHit::GenHeader(u16 PacketType, u16 ID)
{
    DestID = ID;
    PACKET_TYPE = PacketType;
    Time = Level().timeServer();
};

void SHit::Read_Packet(NET_Packet Packet)
{
    u16 type_dummy;
    Packet.r_begin(type_dummy);
    Packet.r_u32(Time);
    Packet.r_u16(PACKET_TYPE);
    Packet.r_u16(DestID);
    Read_Packet_Cont(Packet);
};

void SHit::Read_Packet_Cont(NET_Packet Packet)
{
    Packet.r_u16(whoID);
    Packet.r_u16(weaponID);
    Packet.r_dir(dir);
    Packet.r_float(power);
    Packet.r_u16(boneID);
    Packet.r_vec3(p_in_bone_space);
    Packet.r_float(impulse);
    online_combat_standard = false;
    if (IsGameTypeSingle())
    {
        // Reuse a reserved bit of the existing SP u16; packet size is unchanged.
        const u16 flags = Packet.r_u16();
        aim_bullet = (flags & 1u) != 0;
        online_combat_standard = (flags & 2u) != 0;
    }
    else
        aim_bullet = false;
    hit_type = (ALife::EHitType)Packet.r_u16(); // hit type

    if (hit_type == ALife::eHitTypeFireWound)
    {
        Packet.r_float(armor_piercing);
    }
    if (PACKET_TYPE == GE_HIT_STATISTIC)
    {
        Packet.r_u32(BulletID);
        Packet.r_u32(SenderID);
    }
}

void SHit::Write_Packet_Cont(NET_Packet& Packet)
{
    Packet.w_u16(whoID);
    Packet.w_u16(weaponID);
    Packet.w_dir(dir);
    Packet.w_float(power);
    Packet.w_u16(boneID);
    Packet.w_vec3(p_in_bone_space);
    Packet.w_float(impulse);
    if (IsGameTypeSingle())
        Packet.w_u16(u16((aim_bullet ? 1u : 0u) | (online_combat_standard ? 2u : 0u)));
    Packet.w_u16(u16(hit_type & 0xffff));
    if (hit_type == ALife::eHitTypeFireWound)
    {
        Packet.w_float(armor_piercing);
    }
    if (PACKET_TYPE == GE_HIT_STATISTIC)
    {
        Packet.w_u32(BulletID);
        Packet.w_u32(SenderID);
    }
}
void SHit::Write_Packet(NET_Packet& Packet)
{
    Packet.w_begin(M_EVENT);
    Packet.w_u32(Time);
    Packet.w_u16(u16(PACKET_TYPE & 0xffff));
    Packet.w_u16(u16(DestID & 0xffff));

    Write_Packet_Cont(Packet);
};

#ifdef DEBUG
void SHit::_dump()
{
    Msg("SHit::_dump()---begin");
    Log("power=", power);
    Log("impulse=", impulse);
    Log("dir=", dir);
    Log("whoID=", whoID);
    Log("weaponID=", weaponID);
    Log("element=", boneID);
    Log("p_in_bone_space=", p_in_bone_space);
    Log("hit_type=", (int)hit_type);
    Log("armor_piercing=", armor_piercing);
    Msg("SHit::_dump()---end");
}
#endif

namespace OnlineCombat
{
const Profile& profile()
{
    static const Profile result = [] {
        Profile p;
        constexpr pcstr section = "online_combat_standard";
        if (!pSettings || !pSettings->section_exist(section))
            return p;
        p.enabled = READ_IF_EXISTS(pSettings, r_bool, section, "enabled", false);
        p.log = READ_IF_EXISTS(pSettings, r_bool, section, "log", false);
#define READ_OC(field) p.field = READ_IF_EXISTS(pSettings, r_float, section, #field, p.field)
        READ_OC(reference_dps); READ_OC(random); READ_OC(impulse); READ_OC(ap);
        READ_OC(armor); READ_OC(hit_fraction); READ_OC(health_hit_part);
        READ_OC(dispersion); READ_OC(range); READ_OC(speed); READ_OC(air);
        READ_OC(reload_pistol); READ_OC(reload_shotgun); READ_OC(reload_rifle); READ_OC(reload_machinegun);
        READ_OC(monster_period); READ_OC(special_period); READ_OC(explosive_period); READ_OC(max_hit);
#undef READ_OC
        clamp(p.random, 0.f, 0.20f);
        clamp(p.hit_fraction, 0.f, 1.f);
        clamp(p.max_hit, 0.001f, 1.f);
        p.enabled = p.enabled && p.reference_dps > 0.f && p.ap > 0.f && p.armor >= 0.f &&
            p.health_hit_part > 0.f && p.impulse >= 0.f && p.dispersion >= 0.f &&
            p.range > 0.f && p.speed > 0.f && p.air > 0.f && p.monster_period > 0.f &&
            p.special_period > 0.f && p.explosive_period > 0.f && p.reload_pistol >= 0.f && p.reload_shotgun >= 0.f &&
            p.reload_rifle >= 0.f && p.reload_machinegun >= 0.f;
        return p;
    }();
    return result;
}

bool eligible(const IGameObject* attacker, const IGameObject* target)
{
    return IsGameTypeSingle() && profile().enabled && attacker && target && attacker != target &&
        !smart_cast<const CActor*>(attacker) && !smart_cast<const CActor*>(target) &&
        smart_cast<const CCustomMonster*>(attacker);
}

float attack_power(float period, float& factor)
{
    const auto& p = profile();
    factor = Random.randF(1.f - p.random, 1.f + p.random);
    // The reference DPS is health loss after the DEFAULT common protection (0.36).
    // Protection is applied once at reception to both melee and firearm hits.
    const float protection = _max(p.hit_fraction, 1.f - p.armor / p.ap) * p.health_hit_part;
    const float nominal = p.reference_dps * _max(0.f, period) / 0.36f;
    const float capped = _min(nominal, p.max_hit / (_max(protection, EPS) * (1.f + p.random)));
    return capped * factor;
}

void prepare_attack_hit(SHit& hit, const IGameObject* attacker, const IGameObject* target,
    float period, float exposure)
{
    if (!eligible(attacker, target) || hit.power <= 0.f || hit.hit_type == ALife::eHitTypeRadiation)
        return;
    const auto& p = profile();
    if (!(period > 0.f))
        period = p.monster_period;
    float factor;
    hit.power = attack_power(period, factor) * clampr(exposure, 0.f, 1.f);
    hit.impulse = p.impulse * hit.power;
    hit.online_combat_standard = true;
    hit.aim_bullet = false;
    if (p.log)
        Msg("[OC_ATTACK] t=%u src=%u dst=%u attack period=%.3f factor=%.3f raw=%.5f",
            Device.dwTimeGlobal, unsigned(attacker->ID()), unsigned(target->ID()), period, factor, hit.power);
}

void prepare_received_hit(SHit& hit, IGameObject* target)
{
    if (!eligible(hit.who, target))
    {
        hit.online_combat_standard = false;
        return;
    }
    const auto& p = profile();
    // Fallback for attributed mutant special attacks and human knife/melee attacks.
    // Unmarked human FireWound is intentionally left alone (Gauss or unsupported shots).
    const bool human = smart_cast<const CAI_Stalker*>(hit.who) != nullptr;
    if (!hit.online_combat_standard && (!human || hit.hit_type == ALife::eHitTypeWound ||
            hit.hit_type == ALife::eHitTypeWound_2) &&
        hit.power > 0.f && hit.hit_type != ALife::eHitTypeRadiation)
    {
        float factor;
        hit.power = attack_power(p.special_period, factor);
        hit.impulse = p.impulse * hit.power;
        hit.online_combat_standard = true;
        if (p.log)
            Msg("[OC_ATTACK] t=%u src=%u dst=%u special period=%.3f factor=%.3f raw=%.5f",
                Device.dwTimeGlobal, unsigned(hit.whoID), unsigned(target->ID()), p.special_period, factor, hit.power);
    }
    if (!hit.online_combat_standard)
        return;
    const float protection = _max(p.hit_fraction, 1.f - p.armor / p.ap) * p.health_hit_part;
    hit.power = _min(p.max_hit, _max(0.f, hit.power * protection));
    hit.impulse = p.impulse * hit.power;
    hit.armor_piercing = p.ap;
    hit.aim_bullet = false;
    hit.add_wound = false;
    if (p.log)
        Msg("[OC_HIT] t=%u src=%u dst=%u type=%u damage=%.5f",
            Device.dwTimeGlobal, unsigned(hit.whoID), unsigned(target->ID()), unsigned(hit.hit_type), hit.power);
}
}
