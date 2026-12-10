////////////////////////////////////////////////////////////////////////////
//	Module 		: object_handler_planner.h
//	Created 	: 11.03.2004
//  Modified 	: 01.12.2004
//	Author		: Dmitriy Iassenev
//	Description : Object handler action planner
////////////////////////////////////////////////////////////////////////////

#pragma once

#include "action_planner.h"
// #include "xrGameAI/Monsters/ai_stalker.h"
#include "../../xrGameNPC/ai_stalker.h"

class CAI_Stalker;
class CInventoryItem;
class CWeapon;
class CMissile;
class CFoodItem;

namespace ObjectHandlerSpace
{
enum EWorldProperties : u32;
};

namespace MonsterSpace
{
enum EObjectAction : u32;
};

class CObjectHandlerPlanner : public CActionPlanner<CAI_Stalker, true>
{
public:
    typedef CActionPlanner<CAI_Stalker, true> inherited;
    typedef GraphEngineSpace::_solver_value_type _value_type;
    typedef GraphEngineSpace::_solver_condition_type _condition_type;
    typedef ObjectHandlerSpace::EWorldProperties EWorldProperties;
    typedef MonsterSpace::EObjectAction EObjectAction;
    typedef CActionBase<CAI_Stalker> CSActionBase;

private:
    u32 m_min_queue_size;
    u32 m_max_queue_size;
    u32 m_min_queue_interval;
    u32 m_max_queue_interval;
    u32 m_queue_size;
    u32 m_queue_interval;
    u32 m_next_time_change;

private:
    void add_evaluators(CWeapon* weapon);
    void add_operators(CWeapon* weapon);
    void add_evaluators(CMissile* missile);
    void add_operators(CMissile* missile);
    void remove_evaluators(IGameObject* object);
    void remove_operators(IGameObject* object);
    void init_storage();
    IC EWorldProperties object_property(EObjectAction object_action) const;
#ifdef LOG_ACTION
public:
    virtual LPCSTR action2string(const _action_id_type& action_id);
    virtual LPCSTR property2string(const _condition_type& property_id);
#endif

public:
    IC _condition_type uid(const u32 id1, const u32 id0) const;
    IC bool object_action(_condition_type action_id, IGameObject* object);
    IC u16 current_action_object_id() const;
    IC u32 current_action_state_id() const;
    IC u16 action_object_id(_condition_type action_id) const;
    IC u32 action_state_id(_condition_type action_id) const;
    IC void add_condition(CSActionBase* action, u16 id, EWorldProperties property, _value_type value);
    IC void add_effect(CSActionBase* action, u16 id, EWorldProperties property, _value_type value);
    IC CAI_Stalker& object() const;

public:
    virtual void setup(CAI_Stalker* object);
    virtual void update();
    void add_item(CInventoryItem* inventory_item);
    void remove_item(CInventoryItem* inventory_item);
    // Average pause per shot, from the same parameters used by QueueWait.
    float npc_combat_queue_pause(int magazine_size) const
    {
        const float max_burst = float(_max(1, magazine_size));
        const float lo = _min(float(m_min_queue_size), max_burst);
        const float hi = _min(float(m_max_queue_size), max_burst);
        const float count = _max(1.f, 0.5f * (lo + hi));
        const float pause_ms = 0.5f * (float(m_min_queue_interval) + float(m_max_queue_interval));
        return pause_ms * 0.001f / count;
    }
    void set_goal(EObjectAction object_action, CGameObject* game_object, u32 min_queue_size, u32 max_queue_size,
        u32 min_queue_interval, u32 max_queue_interval);
};

#include "object_handler_planner_inline.h"
