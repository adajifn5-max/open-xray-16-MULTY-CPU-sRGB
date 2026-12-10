// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "melee_checker.h"
#include "base_monster.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "xrEngine/xr_collide_form.h"
#include "OnlineCombatStandard.h"
// #include "Level.h"
// #include "../../xrGameWorld/Level.h"
#include "../xrGameWorld/Level.h"

#define MAX_TRACE_ENEMY_RANGE 6.f

//float CMeleeChecker::distance_to_enemy(const CEntityAlive* enemy)
//{
//    float dist = enemy->Position().distance_to(m_object->Position());
//    if (dist > MAX_TRACE_ENEMY_RANGE)
//        return dist;
//
//    Fvector enemy_center;
//    enemy->Center(enemy_center);
//
//    Fvector my_head_pos = get_head_position(m_object);
//
//    Fvector dir;
//    dir.sub(enemy_center, my_head_pos);
//    dir.normalize_safe();
//
//    collide::ray_defs r_query(
//        my_head_pos, dir, MAX_TRACE_ENEMY_RANGE, CDB::OPT_CULL | CDB::OPT_ONLYNEAREST, collide::rqtObject);
//    r_res.r_clear();
//
//    if (m_object->GetCForm()->_RayQuery(r_query, r_res))
//    {
//        if (r_res.r_begin()->O == enemy)
//            dist = r_res.r_begin()->range;
//    }
//
//    return (dist);
//}

float CMeleeChecker::distance_to_enemy(
    const CEntityAlive* enemy,
    bool* contact)
{
    if (contact)
        *contact = false;

    float dist =
        enemy->Position().distance_to(m_object->Position());

    const bool standard =
        OnlineCombat::eligible(m_object, enemy);

    if (dist > MAX_TRACE_ENEMY_RANGE && !contact)
        return dist;

    Fvector enemy_center;
    enemy->Center(enemy_center);

    Fvector my_head_pos = get_head_position(m_object);

    Fvector dir;
    dir.sub(enemy_center, my_head_pos);

    const float center_dist = dir.magnitude();

    if (standard && center_dist <= EPS_L)
        return dist;

    dir.normalize_safe();

    const float trace_range = standard
        ? _max(MAX_TRACE_ENEMY_RANGE, center_dist + EPS_L)
        : MAX_TRACE_ENEMY_RANGE;

    const u32 flags = standard
        ? CDB::OPT_ONLYNEAREST
        : CDB::OPT_CULL | CDB::OPT_ONLYNEAREST;

    collide::ray_defs r_query(
        my_head_pos,
        dir,
        trace_range,
        flags,
        collide::rqtObject);

    r_res.r_clear();

    auto* form = standard
        ? enemy->GetCForm()
        : m_object->GetCForm();

    if (form && form->_RayQuery(r_query, r_res)
        && r_res.r_count() > 0)
    {
        if (r_res.r_begin()->O == enemy)
        {
            dist = r_res.r_begin()->range;

            if (contact)
            {
                collide::rq_result obstacle;

                const bool blocked =
                    dist > EPS_L &&
                    Level().ObjectSpace.RayPick(
                        my_head_pos,
                        dir,
                        dist,
                        collide::rqtBoth,
                        obstacle,
                        m_object) &&
                    obstacle.O != enemy;

                *contact = !blocked;
            }
        }
    }

    return dist;
}

void CMeleeChecker::on_hit_attempt(bool hit_success)
{
    // добавить новый элемент в стек
    for (u32 i = HIT_STACK_SIZE - 1; i > 0; i--)
        m_hit_stack[i] = m_hit_stack[i - 1];
    m_hit_stack[0] = hit_success;

    // проверить однородность стека
    bool stack_similar = true;
    for (u32 i = 1; i < HIT_STACK_SIZE; i++)
        if (m_hit_stack[i] != hit_success)
        {
            stack_similar = false;
            break;
        }

    if (!stack_similar)
        return;

    // обновить m_current_min_distance
    if (hit_success)
    {
        if (m_current_min_distance + m_as_step < m_min_attack_distance)
            m_current_min_distance += m_as_step;
        else
            m_current_min_distance = m_min_attack_distance;
    }
    else
    {
        if (m_current_min_distance > m_as_min_dist + m_as_step)
            m_current_min_distance -= m_as_step;
        else
            m_current_min_distance = m_as_min_dist;
    }
}

bool CMeleeChecker::can_start_melee(const CEntityAlive* enemy)
{
    if (!m_object->EnemyMan.see_enemy_now(enemy))
    {
        return false;
    }

    return distance_to_enemy(enemy) < get_min_distance();
}

bool CMeleeChecker::should_stop_melee(const CEntityAlive* enemy)
{
    return distance_to_enemy(enemy) > get_max_distance();
}
