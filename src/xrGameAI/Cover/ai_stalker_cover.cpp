////////////////////////////////////////////////////////////////////////////
//	Module 		: ai_stalker_cover.cpp
//	Created 	: 25.04.2006
//  Modified 	: 25.04.2006
//	Author		: Dmitriy Iassenev
//	Description :
////////////////////////////////////////////////////////////////////////////

#include "pch_script.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../../xrGameNPC/ai_stalker.h"
// #include "xrGameAI/Monsters/ai_stalker_space.h"
#include "../../xrGameNPC/ai_stalker_space.h"
#include "cover_point.h"
#include "cover_evaluators.h"
#include "xrGameAI/Core/ai_space.h"
#include "cover_manager.h"
#include "xrGameAI/Restrictions/stalker_movement_restriction.h"
#include "xrAICore/Navigation/level_graph.h"
#include "xrGameItems/Inventory/inventory_item.h"
#include "xrGameAI/Squad/agent_member_manager.h"
#include "xrGameAI/Memory/memory_manager.h"
#include "xrGameAI/Memory/enemy_manager.h"
#include "stalker_movement_manager_smart_cover.h"
#include "smart_cover.h"
#include "smart_cover_planner_target_selector.h"
#include "smart_cover_animation_planner.h"
#include "script_game_object.h"
// #include "xrGameAI/Monsters/stalker_decision_space.h"
#include "../../xrGameNPC/stalker_decision_space.h"
#include "xrGameItems/Weapons/Weapon.h"
#include "Actor.h"
#include "ActorCombatLog.h"

extern const float MIN_SUITABLE_ENEMY_DISTANCE = 3.f;
static constexpr u32 NO_COVER_RETRY_TIME = 2000;
static constexpr float NO_COVER_SELF_DISTANCE = 2.f;
static constexpr float NO_COVER_ENEMY_DISTANCE = 3.f;

#ifdef _DEBUG
static int g_advance_search_count = 0;
static int g_near_cover_search_count = 0;
static int g_far_cover_search_count = 0;
#endif // _DEBUG
static bool ac_cover_enabled(CAI_Stalker& npc)
{
    if (!ActorCombatLogEnabled() || !IsGameTypeSingle())
        return false;

    const auto* enemy = npc.memory().enemy().selected();

    return enemy && smart_cast<const CActor*>(enemy);
}
void CAI_Stalker::subscribe_on_best_cover_changed(const on_best_cover_changed_delegate& delegate)
{
    VERIFY(m_cover_delegates.end() == std::find(m_cover_delegates.begin(), m_cover_delegates.end(), delegate));
    m_cover_delegates.push_back(delegate);
}

void CAI_Stalker::unsubscribe_on_best_cover_changed(const on_best_cover_changed_delegate& delegate)
{
    cover_delegates::iterator I = std::find(m_cover_delegates.begin(), m_cover_delegates.end(), delegate);
    VERIFY(I != m_cover_delegates.end());
    m_cover_delegates.erase(I);
}

void CAI_Stalker::on_best_cover_changed(const CCoverPoint* new_cover, const CCoverPoint* old_cover)
{
#if 0
	if (new_cover) {
		if (!new_cover->m_is_smart_cover)
			Msg							("[%6d][%s], now it is cover", Device.dwTimeGlobal, cName().c_str());
		else
			Msg							(
				"[%6d][%s], now it is smart cover %s",
				Device.dwTimeGlobal,
				cName().c_str(),
				static_cast<smart_cover::cover const *>(new_cover)->object().cName().c_str()
			);
	}
#endif

    cover_delegates::const_iterator I = m_cover_delegates.begin();
    cover_delegates::const_iterator E = m_cover_delegates.end();
    for (; I != E; ++I)
        (*I)(new_cover, old_cover);
}

void CAI_Stalker::compute_enemy_distances(float& minimum_enemy_distance, float& maximum_enemy_distance)
{
    minimum_enemy_distance = MIN_SUITABLE_ENEMY_DISTANCE;
    maximum_enemy_distance = 4.f;

    if (!best_weapon())
        return;

    const int weapon_type = best_weapon()->object().ef_weapon_type();
    switch (StalkerSpace::convert_weapon_type(weapon_type))
    {
    case StalkerSpace::WeaponTypes::Pistol:
        maximum_enemy_distance = 10.f;
        break;

    case StalkerSpace::WeaponTypes::Shotgun:
        maximum_enemy_distance = 5.f;
        break;

    case StalkerSpace::WeaponTypes::SniperRifle:
        minimum_enemy_distance = 20.f;
        break;

    default:
        maximum_enemy_distance = 20.f;
        break;
    }

    minimum_enemy_distance = std::min(minimum_enemy_distance, maximum_enemy_distance);
    maximum_enemy_distance = std::max(minimum_enemy_distance, maximum_enemy_distance);
}

const CCoverPoint* CAI_Stalker::find_best_cover(const Fvector& position_to_cover_from)
{
#ifdef _DEBUG
//	Msg									("* [%6d][%s] search for new cover performed",Device.dwTimeGlobal,*cName());
#endif
#ifdef _DEBUG
    ++g_near_cover_search_count;
#endif
    float minimum_enemy_distance, maximum_enemy_distance;
    compute_enemy_distances(minimum_enemy_distance, maximum_enemy_distance);

    if (!best_weapon())
        m_ce_best->can_use_smart_covers(false);
    else
    {
        CWeapon* weapon = smart_cast<CWeapon*>(best_weapon());
        if (!weapon)
            m_ce_best->can_use_smart_covers(false);
        else
        {
            if (weapon->BaseSlot() != INV_SLOT_3)
                m_ce_best->can_use_smart_covers(false);
            else
                m_ce_best->can_use_smart_covers(true);
        }
    }

    m_ce_best->setup(position_to_cover_from, minimum_enemy_distance, maximum_enemy_distance, minimum_enemy_distance);
    const CCoverPoint* point =
        ai().cover_manager().best_cover(Position(), 20.f, *m_ce_best, CStalkerMovementRestrictor(this, true));
    if (point)
        return (point);

#ifdef _DEBUG
    ++g_far_cover_search_count;
#endif
    m_ce_best->setup(position_to_cover_from, minimum_enemy_distance, maximum_enemy_distance, minimum_enemy_distance);
    point = ai().cover_manager().best_cover(Position(), 30.f, *m_ce_best, CStalkerMovementRestrictor(this, true));
    return (point);
}

float CAI_Stalker::best_cover_value(const Fvector& position_to_cover_from)
{
    m_ce_best->setup(position_to_cover_from, MIN_SUITABLE_ENEMY_DISTANCE, 30.f, MIN_SUITABLE_ENEMY_DISTANCE);
    m_ce_best->initialize(Position(), true);
    m_ce_best->evaluate(m_best_cover, CStalkerMovementRestrictor(this, true).weight(m_best_cover));
    return (m_ce_best->best_value());
}

void CAI_Stalker::best_cover_can_try_advance()
{
    if (!m_best_cover_actual)
        return;

    if (m_best_cover_advance_cover == m_best_cover)
        return;
        if (!m_best_cover_can_try_advance &&
        ac_cover_enabled(*this))
    {
        Msg("[AC_COVER] t=%u npc=%u "
            "event=advance_allowed vertex=%d",
            Device.dwTimeGlobal,
            unsigned(ID()),
            m_best_cover ?
                int(m_best_cover->level_vertex_id()) : -1);
    }
    m_best_cover_can_try_advance = true;
}

//void CAI_Stalker::update_best_cover_actuality(const Fvector& position_to_cover_from)
void CAI_Stalker::update_best_cover_actuality(
    const Fvector& position_to_cover_from,
    bool allow_advance)
{
    if (!m_best_cover_actual)
        return;

   /* if (!m_best_cover)
    {
        m_best_cover_actual = false;
        return;
    }*/

    if (!m_best_cover)
{
    const bool time_expired =
        Device.dwTimeGlobal - m_no_cover_search_time >=
        NO_COVER_RETRY_TIME;

    const bool self_moved =
        Position().distance_to_sqr(m_no_cover_self_position) >=
        _sqr(NO_COVER_SELF_DISTANCE);

    const bool enemy_moved =
        position_to_cover_from.distance_to_sqr(
            m_no_cover_enemy_position) >=
        _sqr(NO_COVER_ENEMY_DISTANCE);

    /*if (time_expired || self_moved || enemy_moved)
        m_best_cover_actual = false;*/
        if (time_expired || self_moved || enemy_moved)
    {
        if (ac_cover_enabled(*this))
        {
            Msg("[AC_COVER] t=%u npc=%u event=retry "
                "reason=no_cover "
                "time_expired=%u self_moved=%u "
                "enemy_moved=%u elapsed=%u "
                "self_dist=%.3f enemy_dist=%.3f",
                Device.dwTimeGlobal,
                unsigned(ID()),
                unsigned(time_expired),
                unsigned(self_moved),
                unsigned(enemy_moved),
                Device.dwTimeGlobal - m_no_cover_search_time,
                Position().distance_to(
                    m_no_cover_self_position),
                position_to_cover_from.distance_to(
                    m_no_cover_enemy_position));
        }

        m_best_cover_actual = false;
    }

    return;
}

    if (m_best_cover->m_is_smart_cover)
    {
        float value;
        smart_cover::cover const* cover = static_cast<smart_cover::cover const*>(m_best_cover);
        smart_cover::loophole* loophole = cover->best_loophole(
            position_to_cover_from, value, false, movement().current_params().cover() == m_best_cover);
        if (!loophole)
        {
                        if (ac_cover_enabled(*this))
            {
                Msg("[AC_COVER] t=%u npc=%u event=invalidate "
                    "reason=no_loophole vertex=%u",
                    Device.dwTimeGlobal,
                    unsigned(ID()),
                    m_best_cover->level_vertex_id());
            }
            m_ce_best->invalidate();
            m_best_cover_actual = false;
            return;
        }
    }

    if (m_best_cover->position().distance_to_sqr(position_to_cover_from) < _sqr(MIN_SUITABLE_ENEMY_DISTANCE))
    {
                if (ac_cover_enabled(*this))
        {
            Msg("[AC_COVER] t=%u npc=%u event=invalidate "
                "reason=enemy_too_close vertex=%u "
                "enemy_distance=%.3f threshold=%.3f",
                Device.dwTimeGlobal,
                unsigned(ID()),
                m_best_cover->level_vertex_id(),
                m_best_cover->position().distance_to(
                    position_to_cover_from),
                MIN_SUITABLE_ENEMY_DISTANCE);
        }
        m_best_cover_actual = false;
#if 0 // def _DEBUG
		Msg								("* [%6d][%s] enemy too close",Device.dwTimeGlobal,*cName());
#endif
        return;
    }

    float cover_value = best_cover_value(position_to_cover_from);
    if (cover_value >= m_best_cover_value + 1.f)
    {
        if (ac_cover_enabled(*this))
        {
            Msg("[AC_COVER] t=%u npc=%u event=invalidate "
                "reason=score_deteriorated vertex=%u "
                "reference=%.5g current=%.5g "
                "delta=%.5g threshold=1.0",
                Device.dwTimeGlobal,
                unsigned(ID()),
                m_best_cover->level_vertex_id(),
                m_best_cover_value,
                cover_value,
                cover_value - m_best_cover_value);
        }
        m_best_cover_actual = false;
#if 0 // def _DEBUG
		Msg								("* [%6d][%s] cover became too bad",Device.dwTimeGlobal,*cName());
#endif
        return;
    }

    //	if (cover_value >= 1.5f*m_best_cover_value) {
    //		m_best_cover_actual				= false;
    //		Msg								("* [%6d][%s] cover became too bad2",Device.dwTimeGlobal,*cName());
    //		return;
    //	}

    //if (false) //! m_best_cover_can_try_advance)
     //   return;
    /*if (!m_best_cover_can_try_advance)
    return;*/
    if (!allow_advance || !m_best_cover_can_try_advance)
    return;
    if (m_best_cover_advance_cover == m_best_cover)
        return;

    m_best_cover_advance_cover = m_best_cover;
    m_best_cover_can_try_advance = false;

#ifdef _DEBUG
//	Msg									("* [%6d][%s] advance search performed",Device.dwTimeGlobal,*cName());
#endif
#ifdef _DEBUG
    ++g_advance_search_count;
#endif
    m_ce_best->setup(position_to_cover_from, MIN_SUITABLE_ENEMY_DISTANCE, 60.f, MIN_SUITABLE_ENEMY_DISTANCE);



  //  m_best_cover =
       // ai().cover_manager().best_cover(Position(), 10.f, *m_ce_best, CStalkerMovementRestrictor(this, true));
const CCoverPoint* candidate =
    ai().cover_manager().best_cover(
        Position(), 20.f, *m_ce_best,
        CStalkerMovementRestrictor(this, true));

//if (candidate && candidate != m_best_cover)
//{
//    on_best_cover_changed(candidate, m_best_cover);
//    m_best_cover = candidate;
//    m_best_cover_value = best_cover_value(position_to_cover_from);
//}
    if (candidate && candidate != m_best_cover)
    {
        const bool ac_log = ac_cover_enabled(*this);

        const int old_vertex =
            ac_log ? int(m_best_cover->level_vertex_id()) : -1;

        const float old_reference = m_best_cover_value;

        const float move_distance =
            ac_log ?
            m_best_cover->position().distance_to(
                candidate->position()) : -1.f;

        on_best_cover_changed(candidate, m_best_cover);

        m_best_cover = candidate;

        m_best_cover_value =
            best_cover_value(position_to_cover_from);

        if (ac_log)
        {
            Msg("[AC_COVER] t=%u npc=%u event=advance "
                "result=changed old=%d new=%u "
                "move_dist=%.3f "
                "old_reference=%.5g "
                "old_current=%.5g new_value=%.5g "
                "score_delta=%.5g",
                Device.dwTimeGlobal,
                unsigned(ID()),
                old_vertex,
                m_best_cover->level_vertex_id(),
                move_distance,
                old_reference,
                cover_value,
                m_best_cover_value,
                cover_value - m_best_cover_value);
        }
    }
    else if (ac_cover_enabled(*this))
    {
        Msg("[AC_COVER] t=%u npc=%u event=advance "
            "result=%s vertex=%d current_value=%.5g",
            Device.dwTimeGlobal,
            unsigned(ID()),
            candidate ? "same_cover" : "no_candidate",
            candidate ?
                int(candidate->level_vertex_id()) : -1,
            cover_value);
    }
}

//const CCoverPoint* CAI_Stalker::best_cover(const Fvector& position_to_cover_from)
const CCoverPoint* CAI_Stalker::best_cover(
    const Fvector& position_to_cover_from,
    bool allow_advance)
{
    //	shared_str const					&cover_id = movement().current_params().cover_id();
    //	if (cover_id != "")
    //		return							(ai().cover_manager().smart_cover(cover_id));

   // update_best_cover_actuality(position_to_cover_from);
    update_best_cover_actuality(
    position_to_cover_from, allow_advance);

    if (m_best_cover_actual)
    {
        agent_manager().member().member(this).cover(m_best_cover);
        return (m_best_cover);
    }

    m_best_cover_actual = true;

    /*const CCoverPoint* best_cover = find_best_cover(position_to_cover_from);
    if (best_cover != m_best_cover)
    {
        on_best_cover_changed(best_cover, m_best_cover);
        m_best_cover = best_cover;
        m_best_cover_advance_cover = 0;
        m_best_cover_can_try_advance = false;
    }

    m_best_cover_value = m_best_cover ? best_cover_value(position_to_cover_from) : flt_max;*/

        const bool ac_log = ac_cover_enabled(*this);

    const CCoverPoint* ac_old_cover = m_best_cover;

    const int ac_old_vertex =
        ac_log && ac_old_cover ?
        int(ac_old_cover->level_vertex_id()) : -1;

    const float ac_old_value =
        ac_log && ac_old_cover ?
        m_best_cover_value : flt_max;

    const CCoverPoint* best_cover =
        find_best_cover(position_to_cover_from);

    const bool ac_changed = best_cover != m_best_cover;

    const float ac_move_distance =
        ac_log && ac_old_cover && best_cover ?
        ac_old_cover->position().distance_to(
            best_cover->position()) : -1.f;

    if (best_cover != m_best_cover)
    {
        on_best_cover_changed(best_cover, m_best_cover);
        m_best_cover = best_cover;
        m_best_cover_advance_cover = 0;
        m_best_cover_can_try_advance = false;
    }

    m_best_cover_value =
        m_best_cover ?
        best_cover_value(position_to_cover_from) : flt_max;

    if (ac_log)
    {
        Msg("[AC_COVER] t=%u npc=%u event=search "
            "old=%d new=%d changed=%u "
            "move_dist=%.3f "
            "old_reference=%.5g new_value=%.5g",
            Device.dwTimeGlobal,
            unsigned(ID()),
            ac_old_vertex,
            m_best_cover ?
                int(m_best_cover->level_vertex_id()) : -1,
            unsigned(ac_changed),
            ac_move_distance,
            ac_old_value,
            m_best_cover_value);
    }

    if (!m_best_cover)
{
    m_no_cover_search_time = Device.dwTimeGlobal;
    m_no_cover_self_position = Position();
    m_no_cover_enemy_position = position_to_cover_from;
}

    agent_manager().member().member(this).cover(m_best_cover);

    return (m_best_cover);
}

void CAI_Stalker::on_restrictions_change()
{
    inherited::on_restrictions_change();
    m_best_cover_actual = false;
#ifdef _DEBUG
    Msg("* [%6d][%s] on_restrictions_change", Device.dwTimeGlobal, cName().c_str());
#endif
}

void CAI_Stalker::on_enemy_change(const CEntityAlive* enemy)
{
    inherited::on_enemy_change(enemy);
    m_item_actuality = false;
    m_best_cover_actual = false;
#ifdef _DEBUG
//	Msg									("* [%6d][%s] on_enemy_change",Device.dwTimeGlobal,*cName());
#endif
}

void CAI_Stalker::on_danger_location_add(const CDangerLocation& location)
{
    if (!m_best_cover)
        return;

    if (m_best_cover->position().distance_to_sqr(location.position()) <= _sqr(location.m_radius))
    {
#ifdef _DEBUG
//		Msg								("* [%6d][%s] on_danger_add",Device.dwTimeGlobal,*cName());
#endif
        m_best_cover_actual = false;
    }
}

void CAI_Stalker::on_danger_location_remove(const CDangerLocation& location)
{
    if (!m_best_cover)
    {
        if (Position().distance_to_sqr(location.position()) <= _sqr(location.m_radius))
        {
#ifdef _DEBUG
//			Msg							("* [%6d][%s] on_danger_remove",Device.dwTimeGlobal,*cName());
#endif
            m_best_cover_actual = false;
        }

        return;
    }

    if (m_best_cover->position().distance_to_sqr(location.position()) <= _sqr(location.m_radius))
    {
#ifdef _DEBUG
//		Msg								("* [%6d][%s] on_danger_remove",Device.dwTimeGlobal,*cName());
#endif
        m_best_cover_actual = false;
    }
}

void CAI_Stalker::on_cover_blocked(const CCoverPoint* cover)
{
#ifdef _DEBUG
//	Msg									("* [%6d][%s] cover is blocked",Device.dwTimeGlobal,*cName());
#endif
    m_best_cover_actual = false;
}

void CAI_Stalker::best_cover_invalidate() { m_best_cover_actual = false; }
bool CAI_Stalker::use_smart_covers_only() const
{
    VERIFY(m_ce_best);
    return (m_ce_best->use_smart_covers_only());
}

void CAI_Stalker::use_smart_covers_only(bool value)
{
    VERIFY(m_ce_best);
    m_ce_best->use_smart_covers_only(value);
}
