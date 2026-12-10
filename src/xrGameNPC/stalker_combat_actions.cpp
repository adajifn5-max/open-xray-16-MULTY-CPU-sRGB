////////////////////////////////////////////////////////////////////////////
//	Module 		: stalker_combat_actions.cpp
//	Created 	: 25.03.2004
//  Modified 	: 26.03.2004
//	Author		: Dmitriy Iassenev
//	Description : Stalker combat action classes
////////////////////////////////////////////////////////////////////////////

#include "pch_script.h"
#include "stalker_combat_actions.h"
#include "ai_stalker.h"
#include "script_game_object.h"
#include "script_game_object_impl.h"
#include "stalker_decision_space.h"
#include "xrGameItems/Inventory/Inventory.h"
#include "xrGameAI/Cover/cover_evaluators.h"
#include "xrGameAI/Cover/cover_point.h"
#include "xrGameAI/Cover/cover_manager.h"
#include "xrGameItems/Weapons/Missile.h"
#include "xrGameAI/Restrictions/stalker_movement_restriction.h"
#include "xrGameAI/Movement/movement_manager_space.h"
#include "xrGameAI/Movement/detail_path_manager_space.h"
#include "xrGameAI/Memory/memory_manager.h"
#include "xrGameAI/Memory/enemy_manager.h"
#include "xrGameAI/Memory/visual_memory_manager.h"
#include "xrGameAI/Combat/sight_manager.h"
#include "xrAICore/Navigation/ai_object_location.h"
#include "xrGameAI/Cover/stalker_movement_manager_smart_cover.h"
#include "xrGameAI/Cover/smart_cover.h"
#include "xrGameSound/sound_player.h"
#include "stalker_planner.h"
#include "xrGameAI/Squad/agent_member_manager.h"
#include "xrGameAI/Squad/agent_location_manager.h"
#include "xrGameAI/Squad/danger_cover_location.h"
#include "ai_stalker_space.h"
#include "xrGameItems/Weapons/Weapon.h"
#include "xrGameAI/Memory/danger_manager.h"
#include "xrGameAI/Movement/detail_path_manager.h"
#include "xrGameItems/Weapons/WeaponMagazined.h"
#include "stalker_animation_manager.h"
#include "xrGameAI/Memory/hit_memory_manager.h"
#include "xrGameAI/Movement/level_path_manager.h"
#include "Actor.h"
#define DISABLE_COVER_BEFORE_DETOUR

#if 0 // def DEBUG
#define TEST_MENTAL_STATE
#endif // DEBUG

const float TEMP_DANGER_DISTANCE = 5.f;
const u32 TEMP_DANGER_INTERVAL = 120000;

const float CLOSE_MOVE_DISTANCE = -10.f;

const u32 CROUCH_LOOK_OUT_DELTA = 5000;

static const u32 s_wait_enemy_in_smart_cover_time = 30 * 1000;

using namespace StalkerSpace;
using namespace StalkerDecisionSpace;

typedef CStalkerActionBase::edge_value_type _edge_value_type;

#ifdef _DEBUG
//#	define SILENT_COMBAT
#endif

//////////////////////////////////////////////////////////////////////////
// CStalkerActionGetItemToKill
//////////////////////////////////////////////////////////////////////////

CStalkerActionGetItemToKill::CStalkerActionGetItemToKill(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionGetItemToKill::initialize()
{
    inherited::initialize();

    object().sound().remove_active_sounds(u32(eStalkerSoundMaskNoHumming));

    object().sight().setup(
        CSightAction(object().m_best_found_item_to_kill ? &object().m_best_found_item_to_kill->object() : 0, true));

    object().movement().set_mental_state(eMentalStateDanger);
}

void CStalkerActionGetItemToKill::finalize()
{
    inherited::finalize();

    object().sight().clear();
    object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, false));

    if (!object().g_Alive())
        return;

    object().sound().set_sound_mask(0);
}

void CStalkerActionGetItemToKill::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    if (!object().m_best_found_item_to_kill)
        return;

    object().movement().set_level_dest_vertex(
        object().m_best_found_item_to_kill->object().ai_location().level_vertex_id());
    object().movement().set_desired_position(&object().m_best_found_item_to_kill->object().Position());
    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_body_state(
        object().movement().body_state() == eBodyStateCrouch ? eBodyStateCrouch : eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeWalk);
    object().set_goal(eObjectActionIdle);
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionMakeItemKilling
//////////////////////////////////////////////////////////////////////////

CStalkerActionMakeItemKilling::CStalkerActionMakeItemKilling(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionMakeItemKilling::initialize()
{
    inherited::initialize();

    object().sound().remove_active_sounds(u32(eStalkerSoundMaskNoHumming));

    object().sight().clear();
    object().sight().add_action(eSightActionTypeWatchItem,
        xr_new<CSightControlAction>(1.f, 3000, CSightAction(SightManager::eSightTypePathDirection)));
    object().sight().add_action(eSightActionTypeWatchEnemy,
        xr_new<CSightControlAction>(1.f, 3000,
            CSightAction(SightManager::eSightTypePosition, object().memory().enemy().selected()->Position(), false)));

    object().movement().set_mental_state(eMentalStateDanger);
}

void CStalkerActionMakeItemKilling::finalize()
{
    inherited::finalize();

    object().sight().clear();
    object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, false));

    if (!object().g_Alive())
        return;

    object().sound().set_sound_mask(0);
}

void CStalkerActionMakeItemKilling::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    if (!object().m_best_found_ammo)
        return;

    object().movement().set_level_dest_vertex(object().m_best_found_ammo->object().ai_location().level_vertex_id());
    object().movement().set_desired_position(&object().m_best_found_ammo->object().Position());
    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_body_state(eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeWalk);
    object().sight().action(eSightActionTypeWatchEnemy).set_vector3d(object().memory().enemy().selected()->Position());
    object().set_goal(eObjectActionIdle);
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionRetreatFromEnemy
//////////////////////////////////////////////////////////////////////////

CStalkerActionRetreatFromEnemy::CStalkerActionRetreatFromEnemy(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionRetreatFromEnemy::initialize() { inherited::initialize(); }
void CStalkerActionRetreatFromEnemy::finalize()
{
    inherited::finalize();

    if (!object().g_Alive())
        return;

    object().sound().set_sound_mask(0);
}

void CStalkerActionRetreatFromEnemy::execute()
{
    inherited::execute();

    if (!object().memory().enemy().selected())
        return;

    object().movement().set_movement_type(eMovementTypeRun);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStatePanic);
    object().movement().set_body_state(eBodyStateStand);

    CCoverPoint const* point = 0;
    CMemoryInfo mem_object = object().memory().memory(object().memory().enemy().selected());
    if (mem_object.m_object)
    {
        object().m_ce_far->setup(mem_object.m_object_params.m_position, 0.f, 300.f);
        point = ai().cover_manager().best_cover(
            object().Position(), 30.f, *object().m_ce_far, CStalkerMovementRestrictor(m_object, true));
        if (!point)
        {
            object().m_ce_far->setup(mem_object.m_object_params.m_position, 0.f, 300.f);
            point = ai().cover_manager().best_cover(
                object().Position(), 20.f, *object().m_ce_far, CStalkerMovementRestrictor(m_object, true));
        }
    }

    if (point)
    {
        object().movement().set_level_dest_vertex(point->level_vertex_id());
        object().movement().set_desired_position(&point->position());
        object().CObjectHandler::set_goal(eObjectActionIdle);
        object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, false));
    }
    else
    {
        if (object().memory().visual().visible_now(object().memory().enemy().selected()))
        {
            object().movement().set_mental_state(eMentalStateDanger);
            //			u32												min_queue_size, max_queue_size,
            //min_queue_interval,
            // max_queue_interval;
            //			float											distance =
            // object().memory().enemy().selected()->Position().distance_to(object().Position());
            //			select_queue_params								(distance,min_queue_size, max_queue_size,
            //min_queue_interval,
            // max_queue_interval);
            //			object().CObjectHandler::set_goal
            //(eObjectActionFire1,object().best_weapon(),min_queue_size,
            // max_queue_size, min_queue_interval, max_queue_interval);
            fire();
            object().sight().setup(CSightAction(object().memory().enemy().selected(), true, true));
        }
        else
        {
            object().CObjectHandler::set_goal(eObjectActionIdle);
            object().sight().setup(CSightAction(SightManager::eSightTypeCover, true));
        }
    }

#ifndef SILENT_COMBAT
    play_panic_sound(0, 0, 10000);
#endif
}

_edge_value_type CStalkerActionRetreatFromEnemy::weight(
    const CSConditionState& condition0, const CSConditionState& condition1) const
{
    return (_edge_value_type(::Random.randI(15, 20))); //check TEST
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionGetReadyToKill
//////////////////////////////////////////////////////////////////////////

CStalkerActionGetReadyToKill::CStalkerActionGetReadyToKill(
    bool affect_properties, CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
    m_affect_properties = affect_properties;
}

void CStalkerActionGetReadyToKill::initialize()
{
    inherited::initialize();

    m_body_state = object().movement().body_state();
    //	m_movement_type										= Random.randI(2) ? eMovementTypeRun : eMovementTypeWalk;
    //	m_movement_type										= eMovementTypeRun;

    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_nearest_accessible_position();
    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_body_state(m_body_state);
    //	object().movement().set_movement_type				(eMovementTypeRun);
    //	object().sight().setup								(CSightAction(SightManager::eSightTypePathDirection));
    if (m_affect_properties)
    {
        m_storage->set_property(eWorldPropertyInCover, false);
        m_storage->set_property(eWorldPropertyLookedOut, false);
        m_storage->set_property(eWorldPropertyPositionHolded, false);
        m_storage->set_property(eWorldPropertyEnemyDetoured, false);

        m_enable_enemy_change = object().memory().enemy().enable_enemy_change();
        object().memory().enemy().enable_enemy_change(false);
    }
}

void CStalkerActionGetReadyToKill::finalize()
{
    inherited::finalize();

    if (m_affect_properties)
        object().memory().enemy().enable_enemy_change(m_enable_enemy_change);
}

void CStalkerActionGetReadyToKill::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    if (!object().m_best_item_to_kill)
        return;

    if (!object().memory().enemy().selected())
        return;

    if (object().movement().detail().distance_to_target() < 2.f)
    {
        object().movement().set_movement_type(eMovementTypeWalk);
        object().sight().setup(CSightAction(SightManager::eSightTypeCurrentDirection));
    }
    else
    {
        object().movement().set_movement_type(eMovementTypeRun);
        object().sight().setup(CSightAction(SightManager::eSightTypePathDirection));
    }

    if (object().movement().detail().distance_to_target() > CLOSE_MOVE_DISTANCE)
        object().movement().set_body_state(eBodyStateStand);
    //	else {
    //		object().movement().set_movement_type	(m_movement_type);
    //	}
    CMemoryInfo const mem_object = object().memory().memory(object().memory().enemy().selected());
    if (mem_object.m_object)
    {
        Fvector const position = mem_object.m_object_params.m_position;
        CCoverPoint const* const point = object().best_cover(position);
        if (point)
        {
            setup_cover(*point);
            //		object().movement().set_movement_type	(eMovementTypeRun);
            if (object().movement().path_completed() || object().Position().distance_to(point->position()) < 1.f)
            {
                //			object().movement().set_body_state	(eBodyStateCrouch);
                object().brain().affect_cover(true);
            }
            else
            {
                //			object().movement().set_body_state	(eBodyStateStand);
                object().brain().affect_cover(false);
            }
        }
        else
        {
            object().brain().affect_cover(true);
            object().movement().set_movement_type(eMovementTypeStand);
            //		object().movement().set_body_state		(eBodyStateCrouch);
            object().movement().set_nearest_accessible_position();
        }
    }

    //	if (object().memory().visual().visible_now(object().memory().enemy().selected()))
    //		object().sight().setup	(CSightAction(object().memory().enemy().selected(),true));
    //	else
    //		object().sight().setup
    //(CSightAction(SightManager::eSightTypePosition,mem_object.m_object_params.m_position,true));

    //	if ((point && !point->position().similar(object().Position(),.5f)) || !object().movement().path_completed())
    //		object().sight().setup			(CSightAction(SightManager::eSightTypePathDirection));

    if (m_affect_properties)
        aim_ready();
    else
        aim_ready_force_full();

    if (object().movement().path_completed())
        object().best_cover_can_try_advance();
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionKillEnemy
//////////////////////////////////////////////////////////////////////////

CStalkerActionKillEnemy::CStalkerActionKillEnemy(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionKillEnemy::initialize()
{
    inherited::initialize();
    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_nearest_accessible_position();
    object().movement().set_mental_state(eMentalStateDanger);
    //	object().movement().set_body_state			(m_storage->property(eWorldPropertyUseCrouchToLookOut) ?
    // eBodyStateCrouch : eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeStand);
    m_storage->set_property(eWorldPropertyLookedOut, false);
    m_storage->set_property(eWorldPropertyPositionHolded, false);
    m_storage->set_property(eWorldPropertyEnemyDetoured, false);
#ifndef SILENT_COMBAT
    play_attack_sound(0, 0, 6000, 4000);
#endif
    object().brain().affect_cover(true);
}

void CStalkerActionKillEnemy::finalize() { inherited::finalize(); }
void CStalkerActionKillEnemy::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    //Alundaio: Prevent Stalkers from shooting at walls for prolonged periods due to kill if not visible
    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (enemy && enemy->g_Alive())
    {
        CMemoryInfo mem_object = object().memory().memory(enemy);
        if (mem_object.m_object)
            object().best_cover(mem_object.m_object_params.m_position);

        if (object().memory().visual().visible_now(enemy))
        {
            object().sight().setup(CSightAction(enemy, true, true));
            fire();
        }
        else
        {
            aim_ready();
            if (mem_object.m_object)
                object().sight().setup(CSightAction(SightManager::eSightTypePosition, mem_object.m_object_params.m_position, true));
        }
    }
    else
        object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, true, true));
    //-Alundaio
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionTakeCover
//////////////////////////////////////////////////////////////////////////

CStalkerActionTakeCover::CStalkerActionTakeCover(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionTakeCover::initialize()
{
    inherited::initialize();
        m_ac_reported_cover = u32(-2);

    m_body_state = object().movement().body_state();
    //	m_movement_type								= Random.randI(2) ? eMovementTypeRun : eMovementTypeWalk;
    m_movement_type = eMovementTypeWalk;

    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_body_state(m_body_state);
    object().movement().set_movement_type(m_movement_type);
    m_storage->set_property(eWorldPropertyLookedOut, false);
    m_storage->set_property(eWorldPropertyPositionHolded, false);
    m_storage->set_property(eWorldPropertyEnemyDetoured, false);

#ifndef SILENT_COMBAT
    if (object().memory().enemy().selected() && object().memory().enemy().selected()->human_being())
    {
        if (object().agent_manager().member().can_cry_noninfo_phrase())
            if (object().Position().distance_to_sqr(object().memory().enemy().selected()->Position()) < _sqr(10.f))
                if (object().memory().visual().visible_now(object().memory().enemy().selected()) &&
                    object().agent_manager().member().group_behaviour())
                    object().sound().play(eStalkerSoundBackup, 0, 0, 6000, 4000);
    }
#endif
}

//void CStalkerActionTakeCover::finalize() { inherited::finalize(); }
void CStalkerActionTakeCover::finalize()
{
    if (actor_combat_log_active())
    {
        Msg("[AC_COVER] t=%u npc=%u event=action_end "
            "in_cover=%u reached_vertex=%d",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            unsigned(m_storage->property(eWorldPropertyInCover)),
            m_ac_reported_cover == u32(-2) ?
                -1 : int(m_ac_reported_cover));
    }

    inherited::finalize();
}
void CStalkerActionTakeCover::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    //Alundaio: verify enemy
    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
        return;

    CMemoryInfo mem_object = object().memory().memory(enemy);
    if (!mem_object.m_object)
        return;

    if (object().movement().detail().distance_to_target() > CLOSE_MOVE_DISTANCE)
        object().movement().set_body_state(eBodyStateStand);
    else
        object().movement().set_movement_type(m_movement_type);

    Fvector position = mem_object.m_object_params.m_position;
    const CCoverPoint* point = object().best_cover(position);
    bool cover_reached = false;
    if (point)
    {
        setup_cover(*point);

       /* if (object().movement().path_completed() && object().Position().distance_to(point->position()) < 1.f)
            object().brain().affect_cover(true);
        else
            object().brain().affect_cover(false);*/
             /*   if (object().movement().path_completed() &&
            object().Position().distance_to(point->position()) < 1.f)*/
        if (point->m_is_smart_cover)
        {
            cover_reached =
                object().movement().current_params().cover() ==
                static_cast<const smart_cover::cover*>(point);
        }
        else
        {
            cover_reached =
                object().movement().path_completed() &&
                object().Position().distance_to_sqr(
                    point->position()) < _sqr(1.f);
        }

        if (cover_reached)
        {
            object().brain().affect_cover(true);

            if (actor_combat_log_active())
            {
                const u32 vertex = point->level_vertex_id();

                if (vertex != m_ac_reported_cover)
                {
                    Msg("[AC_COVER] t=%u npc=%u "
                        "event=reached previous=%d vertex=%u "
                        "changed=%u x=%.3f y=%.3f z=%.3f",
                        Device.dwTimeGlobal,
                        unsigned(object().ID()),
                        int(m_ac_last_reached_cover),
                        vertex,
                        unsigned(
                            m_ac_last_reached_cover != u32(-1) &&
                            m_ac_last_reached_cover != vertex),
                        point->position().x,
                        point->position().y,
                        point->position().z);

                    m_ac_last_reached_cover = vertex;
                    m_ac_reported_cover = vertex;
                }
            }
        }
        else
            object().brain().affect_cover(false);
    }
    else
    {
        object().movement().set_nearest_accessible_position();
        object().brain().affect_cover(true);
    }

    ////if (object().movement().path_completed()) // && (object().memory().enemy().selected()->Position().distance_to_sqr(object().Position()) >= 10.f))
    ////{
    ////    object().best_cover_can_try_advance();
    ////    m_storage->set_property(eWorldPropertyInCover, true);
    //    if (object().movement().path_completed())
    //{
    //    if (actor_combat_log_active() &&
    //        !m_storage->property(eWorldPropertyInCover))
    //    {
    //        const float distance = point ?
    //            object().Position().distance_to(point->position()) :
    //            -1.f;

    //        Msg("[AC_COVER] t=%u npc=%u "
    //            "event=in_cover_set vertex=%d "
    //            "distance=%.3f physically_reached=%u",
    //            Device.dwTimeGlobal,
    //            unsigned(object().ID()),
    //            point ? int(point->level_vertex_id()) : -1,
    //            distance,
    //            unsigned(point && distance < 1.f));
    //    }

    //    object().best_cover_can_try_advance();
    //    m_storage->set_property(eWorldPropertyInCover, true);
    if (cover_reached ||
        (!point && object().movement().path_completed()))
    {
        if (actor_combat_log_active() &&
            !m_storage->property(eWorldPropertyInCover))
        {
            const float distance = point ?
                object().Position().distance_to(point->position()) :
                -1.f;

            Msg("[AC_COVER] t=%u npc=%u "
                "event=in_cover_set vertex=%d "
                "distance=%.3f physically_reached=%u "
                "smart_cover=%u",
                Device.dwTimeGlobal,
                unsigned(object().ID()),
                point ? int(point->level_vertex_id()) : -1,
                distance,
                unsigned(cover_reached),
                unsigned(point && point->m_is_smart_cover));
        }

        if (cover_reached)
            object().best_cover_can_try_advance();

        m_storage->set_property(eWorldPropertyInCover, true);
    }
    

    if (object().memory().visual().visible_now(enemy))
    {
        object().sight().setup(CSightAction(enemy, true, true));
        fire();
    }
    else
    {
        aim_ready();
        //Alundaio: Prevent stalkers from staring at floor or ceiling for this action
        u32 const level_time = object().memory().visual().visible_object_time_last_seen(mem_object.m_object);
        if (Device.dwTimeGlobal >= level_time + 3000 && _abs(
            object().Position().y - mem_object.m_object_params.m_position.y) > 3.5f)
        {
            Fvector3 Vpos = {
                mem_object.m_object_params.m_position.x, object().Position().y + 1.f,
                mem_object.m_object_params.m_position.z
            };
            object().sight().setup(CSightAction(SightManager::eSightTypePosition, Vpos, true));
        }
        else
            object().sight().setup(CSightAction(SightManager::eSightTypePosition, mem_object.m_object_params.m_position,
                                                true));
    }
    //-Alundaio
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionLookOut
//////////////////////////////////////////////////////////////////////////

CStalkerActionLookOut::CStalkerActionLookOut(CAI_Stalker* object, LPCSTR action_name) : inherited(object, action_name)
{
    m_crouch_look_out_random.seed(u32(CPU::QPC() & 0xffffffff));
    m_last_change_time = 0;
}

void CStalkerActionLookOut::initialize()
{
    inherited::initialize();

    if (Device.dwTimeGlobal >= m_last_change_time + CROUCH_LOOK_OUT_DELTA)
    {
        m_storage->set_property(eWorldPropertyUseCrouchToLookOut, !!m_crouch_look_out_random.random(2));
        m_last_change_time = Device.dwTimeGlobal;
    }

    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStateDanger);

    object().movement().set_body_state(
        m_storage->property(eWorldPropertyUseCrouchToLookOut) ? eBodyStateCrouch : eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeWalk);
    object().movement().set_nearest_accessible_position();

    if (object().ready_to_detour())
        aim_ready();
    else
    {
        aim_ready_force_full();
        object().movement().set_movement_type(eMovementTypeStand);
    }

    set_inertia_time(1000);
    object().brain().affect_cover(true);
        m_ac_last_lookout_vertex = u32(-2);
    m_ac_lookout_path_completed = false;

    if (actor_combat_log_active())
    {
        Msg("[AC_LOOKOUT] t=%u npc=%u "
            "event=initialized body=%u movement=%u "
            "inertia=1000",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            unsigned(object().movement().body_state()),
            unsigned(object().movement().movement_type()));
    }
}

float current_cover(CAI_Stalker* object)
{
    Fvector position, direction;
    position = object->eye_matrix.c;
    direction = object->eye_matrix.k;
    collide::rq_result ray_query_result;
    BOOL result = Level().ObjectSpace.RayPick(position, direction, 10.f, collide::rqtStatic, ray_query_result, NULL);

    if (!result)
        return (100.f);

    return (ray_query_result.range);

}
static float current_cover_to(
    CAI_Stalker* object,
    const Fvector& look_position)
{
    const Fvector position = object->eye_matrix.c;

    Fvector direction;
    direction.sub(look_position, position);

    const float distance = direction.magnitude();

    if (distance <= EPS_L)
        return current_cover(object);

    direction.mul(1.f / distance);

    collide::rq_result ray_query_result;

    const BOOL result = Level().ObjectSpace.RayPick(
        position,
        direction,
        10.f,
        collide::rqtStatic,
        ray_query_result,
        NULL);

    if (!result)
        return 100.f;

    return ray_query_result.range;
}
//void CStalkerActionLookOut::finalize() { inherited::finalize(); }
void CStalkerActionLookOut::finalize()
{
    if (actor_combat_log_active())
    {
        Msg("[AC_LOOKOUT] t=%u npc=%u event=end "
            "in_cover=%u looked_out=%u "
            "timer_completed=%u",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            unsigned(m_storage->property(eWorldPropertyInCover)),
            unsigned(m_storage->property(eWorldPropertyLookedOut)),
            unsigned(completed()));
    }

    inherited::finalize();
}
void CStalkerActionLookOut::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
        return;

    CMemoryInfo mem_object = object().memory().memory(enemy);
    if (!mem_object.m_object)
        return;

    ////Alundaio: Prevent stalkers from staring at floor or ceiling for this action
    //u32 const level_time = object().memory().visual().visible_object_time_last_seen(mem_object.m_object);
    //if (Device.dwTimeGlobal >= level_time + 3000 && _abs(
    //    object().Position().y - mem_object.m_object_params.m_position.y) > 3.5f)
    //{
    //    Fvector3 Vpos = {
    //        mem_object.m_object_params.m_position.x, object().Position().y + 1.f,
    //        mem_object.m_object_params.m_position.z
    //    };
    //    object().sight().setup(CSightAction(SightManager::eSightTypePosition, Vpos, true));
    //}
    //else
    //    object().sight().setup(CSightAction(SightManager::eSightTypePosition,
    //                                        mem_object.m_object_params.m_position, true));

    //object().best_cover(mem_object.m_object_params.m_position);
    ////-Alundaio

    //if (current_cover(m_object) >= 3.f)
        Fvector look_position = mem_object.m_object_params.m_position;

    const u32 level_time =
        object().memory().visual().visible_object_time_last_seen(
            mem_object.m_object);

    if (Device.dwTimeGlobal >= level_time + 3000 &&
        _abs(object().Position().y - look_position.y) > 3.5f)
    {
        look_position.y = object().Position().y + 1.f;
    }

    object().sight().setup(
        CSightAction(SightManager::eSightTypePosition,
            look_position, true));

    //object().best_cover(mem_object.m_object_params.m_position);

    ///*if (current_cover_to(m_object, look_position) >= 3.f)
    //{
    //    object().movement().set_nearest_accessible_position();
    //    m_storage->set_property(eWorldPropertyLookedOut, true);
    //    return;*/
    //    const float lookout_clearance =
    //    current_cover_to(m_object, look_position);
    const bool actor_enemy =
    smart_cast<const CActor*>(enemy) != nullptr;

if (!actor_enemy)
    object().best_cover(mem_object.m_object_params.m_position);

const float lookout_clearance =
    current_cover_to(m_object, look_position);

if (actor_enemy)
{
    object().best_cover(
        mem_object.m_object_params.m_position,
        lookout_clearance < 3.f);

    if (!m_storage->property(eWorldPropertyInCover))
        return;
}

    if (lookout_clearance >= 3.f)
    {
        object().movement().set_nearest_accessible_position();

        if (actor_combat_log_active() &&
            !m_storage->property(eWorldPropertyLookedOut))
        {
            Msg("[AC_LOOKOUT] t=%u npc=%u "
                "event=completed reason=clearance "
                "clearance=%.3f elapsed=%u",
                Device.dwTimeGlobal,
                unsigned(object().ID()),
                lookout_clearance,
                Device.dwTimeGlobal - start_level_time());
        }

        m_storage->set_property(eWorldPropertyLookedOut, true);
        return;
    }
    

    Fvector position = mem_object.m_object_params.m_position;
    object().m_ce_close->setup(position, 0.f, 170.f, 10.f);
    const CCoverPoint* point = ai().cover_manager().best_cover(
        object().Position(), 10.f, *object().m_ce_close); //,CStalkerMovementRestrictor(m_object,true,false));
    if (!point || (point->position().similar(object().Position()) && object().movement().path_completed()))
    {
        object().m_ce_close->setup(position, 0.f, 170.f, 10.f);
        point = ai().cover_manager().best_cover(
            object().Position(), 30.f, *object().m_ce_close); //,CStalkerMovementRestrictor(m_object,true,false));
    }

    
            if (actor_combat_log_active())
    {
        const u32 vertex =
            point ? point->level_vertex_id() : u32(-1);

        const bool path_done =
            object().movement().path_completed();

        if (vertex != m_ac_last_lookout_vertex ||
            path_done != m_ac_lookout_path_completed)
        {
            m_ac_last_lookout_vertex = vertex;
            m_ac_lookout_path_completed = path_done;

            Msg("[AC_LOOKOUT] t=%u npc=%u event=search_result "
                "vertex=%d distance=%.3f "
                "path_completed_before=%u movement=%u",
                Device.dwTimeGlobal,
                unsigned(object().ID()),
                int(vertex),
                point ? object().Position().distance_to(
                    point->position()) : -1.f,
                unsigned(path_done),
                unsigned(object().movement().movement_type()));
        }
        }
        if (point)
    {
        object().movement().set_level_dest_vertex(point->level_vertex_id());
        object().movement().set_desired_position(&point->position());
    }
    else
        object().movement().set_nearest_accessible_position();

    //	if (point && point->position().similar(object().Position(),.5f) && object().movement().path_completed()) {
    //		m_storage->set_property			(eWorldPropertyLookedOut,true);
    //		object().movement().set_nearest_accessible_position	();
    //	}
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionHoldPosition
//////////////////////////////////////////////////////////////////////////

CStalkerActionHoldPosition::CStalkerActionHoldPosition(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionHoldPosition::initialize()
{
    inherited::initialize();
    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_nearest_accessible_position();
    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_body_state(
        m_storage->property(eWorldPropertyUseCrouchToLookOut) ? eBodyStateCrouch : eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeStand);

    aim_ready();

    /*set_inertia_time(1000 + ::Random32.random(2000));
    object().brain().affect_cover(true);*/
        const u32 hold_time = 1000 + ::Random32.random(2000);

    set_inertia_time(hold_time);
    object().brain().affect_cover(true);

    m_ac_hold_wait_logged = false;

    if (actor_combat_log_active())
    {
        Msg("[AC_HOLD] t=%u npc=%u event=initialized "
            "inertia=%u body=%u",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            hold_time,
            unsigned(object().movement().body_state()));
    }
}

//void CStalkerActionHoldPosition::finalize() { inherited::finalize(); }
void CStalkerActionHoldPosition::finalize()
{
    if (actor_combat_log_active())
    {
        Msg("[AC_HOLD] t=%u npc=%u event=end "
            "in_cover=%u looked_out=%u held=%u "
            "timer_completed=%u",
            Device.dwTimeGlobal,
            unsigned(object().ID()),
            unsigned(m_storage->property(eWorldPropertyInCover)),
            unsigned(m_storage->property(eWorldPropertyLookedOut)),
            unsigned(m_storage->property(eWorldPropertyPositionHolded)),
            unsigned(completed()));
    }

    inherited::finalize();
}
void CStalkerActionHoldPosition::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    //Alundaio: Cleaned up
    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
        return;

    CMemoryInfo mem_object = object().memory().memory(enemy);
    if (!mem_object.m_object)
        return;

   // object().best_cover(mem_object.m_object_params.m_position);
    const bool actor_enemy =
    smart_cast<const CActor*>(enemy) != nullptr;

if (!actor_enemy)
    object().best_cover(mem_object.m_object_params.m_position);

    //if (current_cover(m_object) < 3.f)
    //    m_storage->set_property(eWorldPropertyLookedOut, false);

    ////Alundaio: Prevent stalkers from staring at floor or ceiling for this action
    //u32 const level_time = object().memory().visual().visible_object_time_last_seen(mem_object.m_object);
    //if (Device.dwTimeGlobal >= level_time + 3000 && _abs(
    //    object().Position().y - mem_object.m_object_params.m_position.y) > 3.5f)
    //{
    //    Fvector3 Vpos = {
    //        mem_object.m_object_params.m_position.x, object().Position().y + 1.f,
    //        mem_object.m_object_params.m_position.z
    //    };
    //    object().sight().setup(CSightAction(SightManager::eSightTypePosition, Vpos, true));
    //}
    //else
    //    object().sight().setup(CSightAction(SightManager::eSightTypePosition, mem_object.m_object_params.m_position,
    //                                        true));
    
        Fvector look_position = mem_object.m_object_params.m_position;

    const u32 level_time =
        object().memory().visual().visible_object_time_last_seen(
            mem_object.m_object);

    if (Device.dwTimeGlobal >= level_time + 3000 &&
        _abs(object().Position().y - look_position.y) > 3.5f)
    {
        look_position.y = object().Position().y + 1.f;
    }

    object().sight().setup(
        CSightAction(SightManager::eSightTypePosition,
            look_position, true));

   /* if (current_cover_to(m_object, look_position) < 3.f)
        m_storage->set_property(eWorldPropertyLookedOut, false);*/
        /*const float lookout_clearance =
        current_cover_to(m_object, look_position);*/
    const float lookout_clearance =
    current_cover_to(m_object, look_position);

if (actor_enemy)
{
    object().best_cover(
        mem_object.m_object_params.m_position,
        lookout_clearance < 3.f);

    if (!m_storage->property(eWorldPropertyInCover))
        return;
}

    if (lookout_clearance < 3.f)
    {
        if (actor_combat_log_active() &&
            m_storage->property(eWorldPropertyLookedOut))
        {
            Msg("[AC_HOLD] t=%u npc=%u "
                "event=reset_looked_out "
                "reason=blocked_view clearance=%.3f",
                Device.dwTimeGlobal,
                unsigned(object().ID()),
                lookout_clearance);
        }

        m_storage->set_property(
            eWorldPropertyLookedOut, false);
    }

    //-Alundaio

    /*if (completed())
    {
        if (object().agent_manager().member().can_detour() ||
            !object().agent_manager().member().cover_detouring() ||
            !fire_make_sense()
        )
        {
            m_storage->set_property(eWorldPropertyPositionHolded, true);
            m_storage->set_property(eWorldPropertyInCover, false);
        }
    }*/
        if (completed())
    {
        const char* reason = nullptr;

        if (object().agent_manager().member().can_detour())
            reason = "can_detour";
        else if (!object().agent_manager().member().cover_detouring())
            reason = "no_cover_detouring";
        else if (!fire_make_sense())
            reason = "fire_no_sense";

        if (reason)
        {
            if (actor_combat_log_active() &&
                !m_storage->property(eWorldPropertyPositionHolded))
            {
                Msg("[AC_HOLD] t=%u npc=%u event=completed "
                    "reason=%s elapsed=%u",
                    Device.dwTimeGlobal,
                    unsigned(object().ID()),
                    reason,
                    Device.dwTimeGlobal - start_level_time());
            }

            m_storage->set_property(
                eWorldPropertyPositionHolded, true);

            m_storage->set_property(
                eWorldPropertyInCover, false);
        }
        else if (actor_combat_log_active() &&
                 !m_ac_hold_wait_logged)
        {
            m_ac_hold_wait_logged = true;

            Msg("[AC_HOLD] t=%u npc=%u "
                "event=continue reason=cover_detouring "
                "elapsed=%u",
                Device.dwTimeGlobal,
                unsigned(object().ID()),
                Device.dwTimeGlobal - start_level_time());
        }
    }

    if (object().agent_manager().member().cover_detouring() && fire_make_sense())
    {
        //		object().sound().play		(eStalkerSoundDetour,3000,3000,10000,10000);
        object().sound().play(eStalkerSoundNeedBackup, 3000, 3000, 10000, 10000);
        fire();
    }
    else
        aim_ready();
    //-Alundaio
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionDetourEnemy
//////////////////////////////////////////////////////////////////////////

CStalkerActionDetourEnemy::CStalkerActionDetourEnemy(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionDetourEnemy::initialize()
{
    inherited::initialize();
    object().agent_manager().member().member(&object()).detour(true);
    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_body_state(eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeRun);

    aim_ready();

#ifdef DISABLE_COVER_BEFORE_DETOUR
    if (/**(Random.randF(1.f) < .8f) && **/ object().agent_manager().member().member(m_object).cover())
        object().agent_manager().location().add(
            xr_new<CDangerCoverLocation>(object().agent_manager().member().member(m_object).cover(), Device.dwTimeGlobal,
                TEMP_DANGER_INTERVAL, TEMP_DANGER_DISTANCE, object().agent_manager().member().mask(&object())));
#endif

    object().agent_manager().member().member(m_object).cover(0);

//#ifndef SILENT_COMBAT
    //Alundaio: Added sanity to make sure enemy exists
    if (object().memory().enemy().selected() && object().memory().enemy().selected()->human_being() && object().agent_manager().member().group_behaviour())
        //object().sound().play(eStalkerSoundNeedBackup);
        object().sound().play(eStalkerSoundDetour);
//#endif
}

void CStalkerActionDetourEnemy::finalize()
{
    inherited::finalize();

    if (object().g_Alive())
        object().agent_manager().member().member(&object()).detour(false);
}

void CStalkerActionDetourEnemy::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
        return;

    CMemoryInfo mem_object = object().memory().memory(enemy);

    if (!mem_object.m_object)
        return;

    if (object().movement().path_completed())
    {
        Fvector position = mem_object.m_object_params.m_position;

        object().m_ce_angle->setup(position, 10.f, object().ffGetRange(), mem_object.m_object_params.m_level_vertex_id);
        const CCoverPoint* point = ai().cover_manager().best_cover(
            object().Position(), 10.f, *object().m_ce_angle, CStalkerMovementRestrictor(m_object, true));
        if (!point)
        {
            object().m_ce_angle->setup(
                position, 10.f, object().ffGetRange(), mem_object.m_object_params.m_level_vertex_id);
            point = ai().cover_manager().best_cover(
                object().Position(), 30.f, *object().m_ce_angle, CStalkerMovementRestrictor(m_object, true));
        }

        if (point)
        {
            object().movement().set_level_dest_vertex(point->level_vertex_id());
            object().movement().set_desired_position(&point->position());
        }
        else
            object().movement().set_nearest_accessible_position();

        if (object().movement().path_completed())
            m_storage->set_property(eWorldPropertyEnemyDetoured, true);
    }

    //Alundaio: Prevent stalkers from staring at floor or ceiling for this action
    u32 const level_time = object().memory().visual().visible_object_time_last_seen(mem_object.m_object);
    if (Device.dwTimeGlobal >= level_time + 3000 && _abs(
        object().Position().y - mem_object.m_object_params.m_position.y) > 3.5f)
    {
        Fvector3 Vpos = {
            mem_object.m_object_params.m_position.x, object().Position().y + 1.f,
            mem_object.m_object_params.m_position.z
        };
        object().sight().setup(CSightAction(SightManager::eSightTypePosition, Vpos, true));
    }
    else
        object().sight().setup(CSightAction(SightManager::eSightTypePosition,
                                            mem_object.m_object_params.m_position, true));
    //-Alundaio
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionPostCombatWait
//////////////////////////////////////////////////////////////////////////

CStalkerActionPostCombatWait::CStalkerActionPostCombatWait(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionPostCombatWait::initialize()
{
    inherited::initialize();

    if (object().movement().current_params().cover())
        return;

    object().movement().set_movement_type(eMovementTypeRun); //Alundaio: Changed from walk to run. (eMovementTypeStand)
    EObjectAction action = eObjectActionAimReady1;
    if (m_storage->property(eWorldPropertyKilledWounded))
        action = eObjectActionIdle;

    if (object().inventory().ActiveItem() && object().best_weapon() &&
        (object().inventory().ActiveItem()->object().ID() == object().best_weapon()->object().ID()))
        object().set_goal(action, object().best_weapon());
    else
    {
        if (object().inventory().ItemFromSlot(INV_SLOT_2))
        {
            CWeaponMagazined* temp = smart_cast<CWeaponMagazined*>(object().inventory().ItemFromSlot(INV_SLOT_2));
            if (object().inventory().ActiveItem() && temp &&
                (object().inventory().ActiveItem()->object().ID() == temp->ID()))
                object().set_goal(action, object().inventory().ItemFromSlot(INV_SLOT_2));
        }
    }

    if (m_storage->property(eWorldPropertyKilledWounded))
        return;

    if (object().memory().enemy().last_enemy() &&
        object().memory().visual().visible_now(object().memory().enemy().last_enemy()))
        object().sight().setup(CSightAction(object().memory().enemy().last_enemy(), true, true));
}

void CStalkerActionPostCombatWait::execute() { inherited::execute(); }
void CStalkerActionPostCombatWait::finalize() { inherited::finalize(); }
//////////////////////////////////////////////////////////////////////////
// CStalkerActionHideFromGrenade
//////////////////////////////////////////////////////////////////////////

CStalkerActionHideFromGrenade::CStalkerActionHideFromGrenade(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionHideFromGrenade::initialize()
{
    inherited::initialize();

    m_storage->set_property(eWorldPropertyUseSuddenness, false);

    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_body_state(eBodyStateStand);
    object().movement().set_movement_type(eMovementTypeRun);
    object().m_ce_best->invalidate();

    m_storage->set_property(eWorldPropertyInCover, false);
    m_storage->set_property(eWorldPropertyLookedOut, false);
    m_storage->set_property(eWorldPropertyPositionHolded, false);
    m_storage->set_property(eWorldPropertyEnemyDetoured, false);
}

void CStalkerActionHideFromGrenade::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    if (!object().memory().danger().selected())
        return;

    Fvector position = object().memory().danger().selected()->position();
    const CCoverPoint* point = object().best_cover(position);
    if (point)
    {
        setup_cover(*point);
        object().movement().set_movement_type(eMovementTypeRun);
    }
    else
    {
        object().movement().set_movement_type(eMovementTypeStand);
        object().movement().set_body_state(eBodyStateCrouch);
    }

    if (!object().memory().enemy().selected())
        object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, true, true));
    else
    {
        CMemoryInfo mem_object = object().memory().memory(object().memory().enemy().selected());

        if (!mem_object.m_object)
        {
            object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, true, true));
            aim_ready();
        }
        else
        {
            if (!m_object->memory().visual().visible_now(object().memory().enemy().selected()))
            {
                if (position.distance_to_sqr(object().Position()) < _sqr(5.f))
                    object().sight().setup(CSightAction(SightManager::eSightTypePathDirection, true, true));
                else
                    object().sight().setup(
                        CSightAction(SightManager::eSightTypePosition, mem_object.m_object_params.m_position, true));

                aim_ready();
            }
            else
            {
                object().sight().setup(CSightAction(object().memory().enemy().selected(), true, true));
                fire();
            }
        }
    }

    if (object().movement().path_completed())
        object().movement().set_body_state(eBodyStateCrouch);
}

void CStalkerActionHideFromGrenade::finalize() { inherited::finalize(); }
//////////////////////////////////////////////////////////////////////////
// CStalkerActionSuddenAttack
//////////////////////////////////////////////////////////////////////////

CStalkerActionSuddenAttack::CStalkerActionSuddenAttack(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionSuddenAttack::initialize()
{
    inherited::initialize();

    object().movement().set_desired_direction(0);
    object().movement().set_path_type(MovementManager::ePathTypeLevelPath);
    object().movement().set_detail_path_type(DetailPathManager::eDetailPathTypeSmooth);
    object().movement().set_mental_state(eMentalStateDanger);

    if (!object().memory().enemy().selected())
        return;

    aim_ready();
}

void CStalkerActionSuddenAttack::finalize() { inherited::finalize(); }
void CStalkerActionSuddenAttack::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    //Alundaio: Removed check to allow stalkers to sneak up on enemy even if they are in a group.
    //if (object().agent_manager().member().combat_members().size() > 1)
    //    m_storage->set_property(eWorldPropertyUseSuddenness,false);
    //Alundaio: END

    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
    {
        m_storage->set_property(eWorldPropertyUseSuddenness, false);
        return;
    }

    CMemoryInfo mem_object = object().memory().memory(enemy);

    if (!mem_object.m_object)
    {
        m_storage->set_property(eWorldPropertyUseSuddenness, false);
        return;
    }

    const bool visible_now = object().memory().visual().visible_now(enemy);
    if (visible_now)
        object().sight().setup(CSightAction(enemy, true));
    else
    {
        //Alundaio: Prevent stalkers from staring at floor or ceiling for this action
        u32 const level_time = object().memory().visual().visible_object_time_last_seen(mem_object.m_object);
        if (Device.dwTimeGlobal >= level_time + 3000 &&
            _abs(object().Position().y - mem_object.m_object_params.m_position.y) > 3.5f)
        {
            const Fvector3 Vpos =
            {
                mem_object.m_object_params.m_position.x,
                object().Position().y + 1.f,
                mem_object.m_object_params.m_position.z
            };
            object().sight().setup(CSightAction(SightManager::eSightTypePosition, Vpos, true));
        }
        else
            object().sight().setup(CSightAction(SightManager::eSightTypePosition,
                                                mem_object.m_object_params.m_position, true));
        //-Alundaio
    }

    if (object().movement().accessible(mem_object.m_object_params.m_level_vertex_id))
        object().movement().set_level_dest_vertex(mem_object.m_object_params.m_level_vertex_id);
    else
    {
        object().movement().set_nearest_accessible_position(
            ai().level_graph().vertex_position(mem_object.m_object_params.m_level_vertex_id),
            mem_object.m_object_params.m_level_vertex_id);
    }

    /*if (!visible_now)
    {
        u32 target_vertex_id = object().movement().level_path().dest_vertex_id();
        if (object().ai_location().level_vertex_id() == target_vertex_id)
        {
            m_storage->set_property(eWorldPropertyUseSuddenness, false);
            return;
        }
    }*/

    const float distance = object().Position().distance_to(mem_object.m_object_params.m_position);
    if (distance >= 15.f)
    {
        object().movement().set_body_state(eBodyStateStand);
        object().movement().set_movement_type(eMovementTypeRun);
    }
    else
    {
        if (distance >= 8.f)
        {
            object().movement().set_body_state(eBodyStateStand);
            object().movement().set_movement_type(eMovementTypeWalk);
        }
        else
        {
            if (distance >= 6.f)
            {
                object().movement().set_body_state(eBodyStateCrouch);
                object().movement().set_movement_type(eMovementTypeRun);
            }
            else
            {
                if ((distance >= 4.f) || !visible_now)
                {
                    object().movement().set_body_state(eBodyStateCrouch);
                    object().movement().set_movement_type(eMovementTypeRun);
                }
                else
                {
                    object().movement().set_body_state(eBodyStateCrouch);
                    object().movement().set_movement_type(eMovementTypeStand);

                    fire();
                }
            }
        }
    }

    CVisualMemoryManager* visual_memory_manager = enemy->visual_memory();
    VERIFY(visual_memory_manager);
    if (enemy->g_Alive() && !visual_memory_manager->visible_now(&object()))
        return;

    m_storage->set_property(eWorldPropertyUseSuddenness, false);
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionKillEnemyIfPlayerOnThePath
//////////////////////////////////////////////////////////////////////////

CStalkerActionKillEnemyIfPlayerOnThePath::CStalkerActionKillEnemyIfPlayerOnThePath(
    CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionKillEnemyIfPlayerOnThePath::initialize()
{
    inherited::initialize();

    object().movement().set_mental_state(eMentalStateDanger);
    object().movement().set_movement_type(eMovementTypeStand);
    object().movement().force_update(true);

    m_storage->set_property(eWorldPropertyInCover, false);
    m_storage->set_property(eWorldPropertyLookedOut, false);
    m_storage->set_property(eWorldPropertyPositionHolded, false);
    m_storage->set_property(eWorldPropertyEnemyDetoured, false);

    play_attack_sound(0, 0, 6000, 4000);

    object().brain().affect_cover(true);
}

void CStalkerActionKillEnemyIfPlayerOnThePath::finalize()
{
    inherited::finalize();

    object().movement().force_update(false);
}

void CStalkerActionKillEnemyIfPlayerOnThePath::execute()
{
#ifdef TEST_MENTAL_STATE
    VERIFY((start_level_time() == Device.dwTimeGlobal) || (object().movement().mental_state() == eMentalStateDanger));
#endif // TEST_MENTAL_STATE

    inherited::execute();

    //Alundaio: Sanity
    if (!object().memory().enemy().selected())
        return;
    //Alundaio: END

    object().sight().setup(CSightAction(object().memory().enemy().selected(), true, true));

    fire();

    CMemoryInfo mem_object = object().memory().memory(object().memory().enemy().selected());
    if (!mem_object.m_object)
        return;

    Fvector position = mem_object.m_object_params.m_position;
    const CCoverPoint* point = object().best_cover(position);
    if (!point)
        return;

    setup_cover(*point);
}

//////////////////////////////////////////////////////////////////////////
// CStalkerActionCriticalHit
//////////////////////////////////////////////////////////////////////////

CStalkerActionCriticalHit::CStalkerActionCriticalHit(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerActionCriticalHit::initialize()
{
    inherited::initialize();

    object().brain().affect_cover(false);
    object().movement().set_movement_type(eMovementTypeStand);

    if (object().inventory().ActiveItem() && object().best_weapon() && (object().inventory().ActiveItem()->object().ID() == object().best_weapon()->object().ID()))
    {
        if (object().memory().enemy().selected())
        {
            u32 min_queue_size, max_queue_size, min_queue_interval, max_queue_interval;
            float distance = object().memory().enemy().selected()->Position().distance_to(object().Position());
            select_queue_params(distance, min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
            object().set_goal(eObjectActionIdle, object().best_weapon(), min_queue_size, max_queue_size,
                              min_queue_interval, max_queue_interval);
        }
        else
        {
            object().set_goal(eObjectActionIdle, object().best_weapon());
        }
    }

    object().sight().setup(CSightAction(SightManager::eSightTypeCurrentDirection, true, true));
    object().sound().play(eStalkerSoundInjuring);
}

void CStalkerActionCriticalHit::finalize()
{
    inherited::finalize();
    m_storage->set_property(eWorldPropertyCriticallyWounded, false);
}

void CStalkerActionCriticalHit::execute() { inherited::execute(); }
//////////////////////////////////////////////////////////////////////////
// CStalkerCombatActionThrowGrenade
//////////////////////////////////////////////////////////////////////////

CStalkerCombatActionThrowGrenade::CStalkerCombatActionThrowGrenade(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name)
{
}

void CStalkerCombatActionThrowGrenade::initialize()
{
    inherited::initialize();

    object().movement().set_mental_state(eMentalStateDanger);

    const CInventoryItem* grenade = object().inventory().ItemFromSlot(GRENADE_SLOT);
    VERIFY(grenade);
    m_grenade_id = grenade->object().ID();

    object().movement().set_movement_type(eMovementTypeStand);
    object().movement().set_body_state(eBodyStateStand);
    object().sound().play(eStalkerSoundThrowGrenade);
    m_storage->set_property(eWorldPropertyStartedToThrowGrenade, true);
}

void CStalkerCombatActionThrowGrenade::finalize()
{
    inherited::finalize();

    m_storage->set_property(eWorldPropertyStartedToThrowGrenade, false);
}

void CStalkerCombatActionThrowGrenade::execute()
{
    inherited::execute();

    const CInventoryItem* grenade = object().inventory().ItemFromSlot(GRENADE_SLOT);
    if (!grenade || grenade->object().ID() != m_grenade_id)
    {
        object().on_throw_completed();
        m_storage->set_property(eWorldPropertyStartedToThrowGrenade, false);
        return;
    }

    const CEntityAlive* enemy = object().memory().enemy().selected();
    if (!enemy)
    {
        m_storage->set_property(eWorldPropertyStartedToThrowGrenade, false);
        return;
    }

    CMemoryInfo mem_object = object().memory().memory(enemy);
    if (!mem_object.m_object)
    {
        m_storage->set_property(eWorldPropertyStartedToThrowGrenade, false);
        return;
    }
    u32 enemy_vertex_id;
    Fvector enemy_position;
    if (object().memory().visual().visible_now(enemy))
    {
        enemy_position = enemy->Position();
        enemy_vertex_id = enemy->ai_location().level_vertex_id();
        object().sight().setup(CSightAction(enemy, true, true));
    }
    else
    {
        enemy_position = mem_object.m_object_params.m_position;
        enemy_vertex_id = mem_object.m_object_params.m_level_vertex_id;
        object().sight().setup(
            CSightAction(SightManager::eSightTypePosition, mem_object.m_object_params.m_position, true));
    }

    Fvector const enemy_direction = Fvector().sub(enemy_position, object().Position()).normalize_safe();
    Fvector const head_direction =
        Fvector().setHP(-object().movement().m_head.current.yaw, -object().movement().m_head.current.pitch);
    float const cos_alpha = head_direction.dotproduct(enemy_direction);

    if (_abs(acosf(cos_alpha)) >= PI_DIV_8)
        return;

    object().throw_target(enemy_position, enemy_vertex_id, const_cast<CEntityAlive*>(enemy));

    u32 min_queue_size, max_queue_size, min_queue_interval, max_queue_interval;
    float distance = enemy->Position().distance_to(object().Position());
    select_queue_params(distance, min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
    object().CObjectHandler::set_goal(
        eObjectActionFire1, &grenade->object(), min_queue_size, max_queue_size, min_queue_interval, max_queue_interval);
}

//////////////////////////////////////////////////////////////////////////
// CStalkerCombatActionSmartCover
//////////////////////////////////////////////////////////////////////////

CStalkerCombatActionSmartCover::CStalkerCombatActionSmartCover(CAI_Stalker* object, LPCSTR action_name)
    : inherited(object, action_name), m_check_can_kill_enemy(false)
{
}

void CStalkerCombatActionSmartCover::initialize()
{
    inherited::initialize();

    m_check_can_kill_enemy = object().movement().check_can_kill_enemy();
    object().movement().check_can_kill_enemy(true);

    object().movement().combat_behaviour(true);
}

void CStalkerCombatActionSmartCover::finalize()
{
    inherited::finalize();

    object().movement().check_can_kill_enemy(m_check_can_kill_enemy);
    object().movement().combat_behaviour(false);
}

void CStalkerCombatActionSmartCover::execute()
{
    inherited::execute();

    // just for debug purposes
    // this can be only in case when solution cannot be built
    if (!object().memory().enemy().selected())
        return;

    CMemoryInfo const mem_object = object().memory().memory(object().memory().enemy().selected());
    if (!mem_object.m_object)
        return;

    Fvector const position = mem_object.m_object_params.m_position;
    CCoverPoint const* cover = object().best_cover(position);
    if (!cover)
    {
        object().movement().set_movement_type(eMovementTypeStand);
        object().movement().set_nearest_accessible_position();
        return;
    }

    setup_cover(*cover);

    CEntityAlive const* enemy = object().memory().enemy().selected();
    if (!enemy)
        return;

    u32 const level_time = object().memory().visual().visible_object_time_last_seen(enemy);
    if (level_time + s_wait_enemy_in_smart_cover_time >= Device.dwTimeGlobal)
        return;

    if (object().agent_manager().member().can_detour() || !object().agent_manager().member().cover_detouring() ||
        !fire_make_sense())
        return;

    m_storage->set_property(eWorldPropertyPositionHolded, true);
    m_storage->set_property(eWorldPropertyInCover, false);
}
