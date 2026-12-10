////////////////////////////////////////////////////////////////////////////
//	Module 		: stalker_combat_action_base.cpp
//	Created 	: 25.03.2004
//  Modified 	: 12.01.2007
//	Author		: Dmitriy Iassenev
//	Description : Stalker base combat action
////////////////////////////////////////////////////////////////////////////

#include "pch_script.h"
#include "stalker_combat_action_base.h"
#include "ai_stalker.h"
#include "ai_stalker_impl.h"
#include "script_game_object.h"
#include "script_game_object_impl.h"
#include "xrGameSound/sound_player.h"
#include "ai_stalker_space.h"
#include "xrGameAI/Memory/memory_manager.h"
#include "xrGameAI/Memory/enemy_manager.h"
#include "xrGameAI/Cover/stalker_movement_manager_smart_cover.h"
#include "xrGameAI/Combat/object_handler.h"
#include "xrGameAI/Squad/agent_manager.h"
#include "xrGameAI/Squad/agent_member_manager.h"
#include "xrGameAI/Squad/agent_enemy_manager.h"
#include "xrGameItems/Inventory/inventory_item.h"
#include "xrGameAI/Cover/smart_cover.h"
#include "Actor.h"
#include "ActorCombatLog.h"
#include "xrGameAI/Memory/visual_memory_manager.h"
// #include "EntityCondition.h"
// #include "../../xrGameplay/EntityCondition.h"
#include "../xrGameplay/EntityCondition.h"

using namespace StalkerSpace;

const float start_fire_angle_difference = PI_DIV_8;

CStalkerActionCombatBase::CStalkerActionCombatBase(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

//void CStalkerActionCombatBase::initialize()
//{
//    inherited::initialize();
//    object().sound().remove_active_sounds(u32(eStalkerSoundMaskNoHumming));
//}

//void CStalkerActionCombatBase::initialize()
//{
//    inherited::initialize();
//    object().sound().remove_active_sounds(u32(eStalkerSoundMaskNoHumming));
//
//    const auto* enemy = object().memory().enemy().selected();
//
//    Msg("[OC_AI] t=%u npc=%u enemy=%d action=%s",
//        m_ac_active = false;
//
//if (ActorCombatLogEnabled() &&
//    IsGameTypeSingle() &&
//    smart_cast<const CActor*>(enemy))
//{
//    m_ac_active = true;
//    m_ac_started = Device.dwTimeGlobal;
//    m_ac_enemy_id = enemy->ID();
//
//    Msg("[AC_AI] t=%u kind=stalker npc=%u "
//        "name=%s enemy=%u phase=begin "
//        "action=\"%s\" dist=%.3f "
//        "visible=%u visible_recent=%u "
//        "hp=%.5f rank=%d",
//        Device.dwTimeGlobal,
//        unsigned(object().ID()),
//        object().cName().c_str(),
//        unsigned(enemy->ID()),
//        m_action_name,
//        object().Position().distance_to(enemy->Position()),
//        unsigned(object().memory().visual()
//            .visible_right_now(enemy)),
//        unsigned(object().memory().visual()
//            .visible_now(enemy)),
//        object().conditions().GetHealth(),
//        int(object().Rank()));
//}
//        Device.dwTimeGlobal,
//        object().ID(),
//        enemy ? int(enemy->ID()) : -1,
//        m_action_name);
//}

void CStalkerActionCombatBase::initialize()
{
    inherited::initialize();
    object().sound().remove_active_sounds(
        u32(eStalkerSoundMaskNoHumming));

    const auto* enemy = object().memory().enemy().selected();

    Msg("[OC_AI] t=%u npc=%u enemy=%d action=%s",
        Device.dwTimeGlobal,
        object().ID(),
        enemy ? int(enemy->ID()) : -1,
        m_action_name);

    m_ac_active = false;

    if (ActorCombatLogEnabled() &&
        IsGameTypeSingle() &&
        enemy &&
        smart_cast<const CActor*>(enemy))
    {
        m_ac_active = true;
        m_ac_started = Device.dwTimeGlobal;
        m_ac_enemy_id = enemy->ID();

        Msg("[AC_AI] t=%u kind=stalker npc=%u "
            "name=%s enemy=%u phase=begin "
            "action=\"%s\" dist=%.3f "
            "visible=%u visible_recent=%u "
            "hp=%.5f rank=%d",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            object().cName().c_str(),
            unsigned(enemy->ID()),
            m_action_name,
            object().Position().distance_to(enemy->Position()),
            unsigned(object().memory().visual()
                .visible_right_now(enemy)),
            unsigned(object().memory().visual()
                .visible_now(enemy)),
            object().conditions().GetHealth(),
            int(object().Rank()));
    }
}

void CStalkerActionCombatBase::finalize()
{
    if (m_ac_active)
{
    Msg("[AC_AI] t=%u kind=stalker npc=%u "
        "enemy=%u phase=end action=\"%s\" "
        "duration=%u alive=%u",
        Device.dwTimeGlobal,
        unsigned(object().ID()),
        m_ac_enemy_id,
        m_action_name,
        Device.dwTimeGlobal - m_ac_started,
        unsigned(object().g_Alive()));

    m_ac_active = false;
}
    inherited::finalize();

    if (!object().g_Alive())
        return;

    object().sound().set_sound_mask(0);
}

bool CStalkerActionCombatBase::fire_make_sense() const { return (object().fire_make_sense()); }
void CStalkerActionCombatBase::fire()
{
    Fvector enemy_position = object().memory().enemy().selected()->Position();
    Fvector object_position = object().Position();
    Fvector direction = Fvector().sub(enemy_position, object_position);
    float yaw, pitch;
    direction.getHP(yaw, pitch);
    const MonsterSpace::SBoneRotation& current_angles = object().movement().head_orientation();
    if (angle_difference(-yaw, current_angles.current.yaw) > start_fire_angle_difference)
    {
        aim_ready();
        return;
    }

    u32 min_queue_size, max_queue_size, min_queue_interval, max_queue_interval;
    float distance = enemy_position.distance_to(object_position);
    select_queue_params(distance, min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
    object().CObjectHandler::set_goal(eObjectActionFire1, object().best_weapon(), min_queue_size, max_queue_size,
        min_queue_interval, max_queue_interval);
}

void CStalkerActionCombatBase::aim_ready()
{
    u32 min_queue_size, max_queue_size, min_queue_interval, max_queue_interval;
    float distance = object().memory().enemy().selected()->Position().distance_to(object().Position());
    select_queue_params(distance, min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
    object().CObjectHandler::set_goal(eObjectActionAimReady1, object().best_weapon(), min_queue_size, max_queue_size,
        min_queue_interval, max_queue_interval);
}

void CStalkerActionCombatBase::aim_ready_force_full()
{
    u32 min_queue_size, max_queue_size, min_queue_interval, max_queue_interval;
    float distance = object().memory().enemy().selected()->Position().distance_to(object().Position());
    select_queue_params(distance, min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
    object().CObjectHandler::set_goal(eObjectActionAimForceFull1, object().best_weapon(), min_queue_size,
        max_queue_size, min_queue_interval, max_queue_interval);
}

void CStalkerActionCombatBase::select_queue_params(const float& distance, u32& min_queue_size, u32& max_queue_size,
    u32& min_queue_interval, u32& max_queue_interval) const
{
    WeaponTypes weapon_type = WeaponTypes::Unknown;
    if (object().best_weapon())
        weapon_type = convert_weapon_type(object().best_weapon()->object().ef_weapon_type());

    switch (weapon_type)
    {
    case WeaponTypes::Pistol:
    {
        if (distance > object().pstl_queue_fire_dist_far())
        {
            min_queue_size = object().pstl_min_queue_size_far();
            max_queue_size = object().pstl_max_queue_size_far();
            min_queue_interval = object().pstl_min_queue_interval_far();
            max_queue_interval = object().pstl_max_queue_interval_far();
        }
        else if (distance > object().pstl_queue_fire_dist_med())
        {
            min_queue_size = object().pstl_min_queue_size_medium();
            max_queue_size = object().pstl_max_queue_size_medium();
            min_queue_interval = object().pstl_min_queue_interval_medium();
            max_queue_interval = object().pstl_max_queue_interval_medium();
        }
        else
        {
            min_queue_size = object().pstl_min_queue_size_close();
            max_queue_size = object().pstl_max_queue_size_close();
            min_queue_interval = object().pstl_min_queue_interval_close();
            max_queue_interval = object().pstl_max_queue_interval_close();
        }

        break;
    }
    case WeaponTypes::Shotgun:
    {
        if (distance > object().shtg_queue_fire_dist_far())
        {
            min_queue_size = object().shtg_min_queue_size_far();
            max_queue_size = object().shtg_max_queue_size_far();
            min_queue_interval = object().shtg_min_queue_interval_far();
            max_queue_interval = object().shtg_max_queue_interval_far();
        }
        else if (distance > object().shtg_queue_fire_dist_med())
        {
            min_queue_size = object().shtg_min_queue_size_medium();
            max_queue_size = object().shtg_max_queue_size_medium();
            min_queue_interval = object().shtg_min_queue_interval_medium();
            max_queue_interval = object().shtg_max_queue_interval_medium();
        }
        else
        {
            min_queue_size = object().shtg_min_queue_size_close();
            max_queue_size = object().shtg_max_queue_size_close();
            min_queue_interval = object().shtg_min_queue_interval_close();
            max_queue_interval = object().shtg_max_queue_interval_close();
        }

        break;
    }
    case WeaponTypes::SniperRifle:
    {
        if (distance > object().snp_queue_fire_dist_far())
        {
            min_queue_size = object().snp_min_queue_size_far();
            max_queue_size = object().snp_max_queue_size_far();
            min_queue_interval = object().snp_min_queue_interval_far();
            max_queue_interval = object().snp_max_queue_interval_far();
        }
        else if (distance > object().snp_queue_fire_dist_med())
        {
            min_queue_size = object().snp_min_queue_size_medium();
            max_queue_size = object().snp_max_queue_size_medium();
            min_queue_interval = object().snp_min_queue_interval_medium();
            max_queue_interval = object().snp_max_queue_interval_medium();
        }
        else
        {
            min_queue_size = object().snp_min_queue_size_close();
            max_queue_size = object().snp_max_queue_size_close();
            min_queue_interval = object().snp_min_queue_interval_close();
            max_queue_interval = object().snp_max_queue_interval_close();
        }

        break;
    }
    case WeaponTypes::SubmashineGun:
    case WeaponTypes::MashineGun:
    {
        if (distance > object().mchg_queue_fire_dist_far())
        {
            min_queue_size = object().mchg_min_queue_size_far();
            max_queue_size = object().mchg_max_queue_size_far();
            min_queue_interval = object().mchg_min_queue_interval_far();
            max_queue_interval = object().mchg_max_queue_interval_far();
        }
        else if (distance > object().mchg_queue_fire_dist_med())
        {
            min_queue_size = object().mchg_min_queue_size_medium();
            max_queue_size = object().mchg_max_queue_size_medium();
            min_queue_interval = object().mchg_min_queue_interval_medium();
            max_queue_interval = object().mchg_max_queue_interval_medium();
        }
        else
        {
            min_queue_size = object().mchg_min_queue_size_close();
            max_queue_size = object().mchg_max_queue_size_close();
            min_queue_interval = object().mchg_min_queue_interval_close();
            max_queue_interval = object().mchg_max_queue_interval_close();
        }

        break;
    }
    default:
    {
        if (distance > object().auto_queue_fire_dist_far())
        {
            min_queue_size = object().auto_min_queue_size_far();
            max_queue_size = object().auto_max_queue_size_far();
            min_queue_interval = object().auto_min_queue_interval_far();
            max_queue_interval = object().auto_max_queue_interval_far();
        }
        else if (distance > object().auto_queue_fire_dist_med())
        {
            min_queue_size = object().auto_min_queue_size_medium();
            max_queue_size = object().auto_max_queue_size_medium();
            min_queue_interval = object().auto_min_queue_interval_medium();
            max_queue_interval = object().auto_max_queue_interval_medium();
        }
        else
        {
            min_queue_size = object().auto_min_queue_size_close();
            max_queue_size = object().auto_max_queue_size_close();
            min_queue_interval = object().auto_min_queue_interval_close();
            max_queue_interval = object().auto_max_queue_interval_close();
        }
    }
    }
}

void CStalkerActionCombatBase::play_panic_sound(
    u32 max_start_time, u32 min_start_time, u32 max_stop_time, u32 min_stop_time, u32 id)
{
    object().sound().play(
        object().memory().enemy().selected()->human_being() ? eStalkerSoundPanicHuman : eStalkerSoundPanicMonster,
        max_start_time, min_start_time, max_stop_time, min_stop_time, id);
}

void CStalkerActionCombatBase::play_attack_sound(
    u32 max_start_time, u32 min_start_time, u32 max_stop_time, u32 min_stop_time, u32 id)
{
    if (!object().memory().enemy().selected()->human_being())
        return;

    if (!object().agent_manager().member().can_cry_noninfo_phrase())
        return;

    u32 sound_type = eStalkerSoundAttackNoAllies;
#ifdef DEBUG
    if (object().agent_manager().member().combat_members().empty())
        Msg("! I am in combat, but there is no combat members at all (including me), "
            "npc[%s],team[%d],squad[%d],group[%d]",
            object().cName().c_str(), object().g_Team(), object().g_Squad(), object().g_Group());
#endif // DEBUG

    if (object().agent_manager().member().combat_members().size() > 1)
    {
        if (object().agent_manager().enemy().enemies().size() > 1)
            sound_type = eStalkerSoundAttackAlliesSeveralEnemies;
        else
            sound_type = eStalkerSoundAttackAlliesSingleEnemy;
    }
    else
        sound_type = eStalkerSoundAttackNoAllies;

    object().sound().play(sound_type, max_start_time, min_start_time, max_stop_time, min_stop_time, id);
}

void CStalkerActionCombatBase::play_start_search_sound(
    u32 max_start_time, u32 min_start_time, u32 max_stop_time, u32 min_stop_time, u32 id)
{
    if (!object().agent_manager().member().can_cry_noninfo_phrase())
        return;

#ifdef DEBUG
    if (object().agent_manager().member().combat_members().empty())
        Msg("! I am in combat, but there is no combat members at all (including me), "
            "npc[%s],team[%d],squad[%d],group[%d]",
            object().cName().c_str(), object().g_Team(), object().g_Squad(), object().g_Group());
#endif // DEBUG

    bool search_with_allies = object().agent_manager().member().combat_members().size() > 1;

    object().sound().play(search_with_allies ? eStalkerSoundSearch1WithAllies : eStalkerSoundSearch1NoAllies,
        max_start_time, min_start_time, max_stop_time, min_stop_time, id);
}

void CStalkerActionCombatBase::play_enemy_lost_sound(
    u32 max_start_time, u32 min_start_time, u32 max_stop_time, u32 min_stop_time, u32 id)
{
    if (!object().agent_manager().member().can_cry_noninfo_phrase())
        return;

#ifdef DEBUG
    if (object().agent_manager().member().combat_members().empty())
        Msg("! I am in combat, but there is no combat members at all (including me), "
            "npc[%s],team[%d],squad[%d],group[%d]",
            object().cName().c_str(), object().g_Team(), object().g_Squad(), object().g_Group());
#endif // DEBUG

    bool search_with_allies = object().agent_manager().member().combat_members().size() > 1;

    object().sound().play(search_with_allies ? eStalkerSoundEnemyLostWithAllies : eStalkerSoundEnemyLostNoAllies,
        max_start_time, min_start_time, max_stop_time, min_stop_time, id);
}

void CStalkerActionCombatBase::setup_cover(CCoverPoint const& cover)
{
    if (cover.m_is_smart_cover)
    {
        object().movement().target_params().cover_id(static_cast<smart_cover::cover const&>(cover).id());
        return;
    }

    object().movement().set_level_dest_vertex(cover.level_vertex_id());
    object().movement().set_desired_position(&cover.position());
}
