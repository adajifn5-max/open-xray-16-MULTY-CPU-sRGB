#include "pch_script.h"
#include "monster_enemy_memory.h"
#include "base_monster.h"
#include "xrGameAI/Memory/memory_manager.h"
#include "xrGameAI/Memory/visual_memory_manager.h"
#include "xrGameAI/Memory/enemy_manager.h"
#include "xrAICore/Navigation/ai_object_location.h"
#include "monster_home.h"
#include "dog.h"
#include "ai_monster_squad.h"
#include "ai_monster_squad_manager.h"
#include "Actor.h"
#include "actor_memory.h"
#include "ActorCombatLog.h"
#include "xrGameAI/Core/ai_space.h"
#include "xrAICore/Navigation/level_graph.h"
extern XRGAMEPLAY_API CActor* g_actor;

void CMonsterEnemyMemory::update()
{
    VERIFY(monster->g_Alive());

    CMonsterHitMemory& monster_hit_memory = monster->HitMemory;

    auto const& objects = monster->memory().enemy().objects();

    if (monster_hit_memory.is_hit() && time() < monster_hit_memory.get_last_hit_time() + 1000)
    {
        if (CEntityAlive* enemy = smart_cast<CEntityAlive*>(monster->HitMemory.get_last_hit_object()))
        {
            if (monster->CCustomMonster::useful(&monster->memory().enemy(), enemy) &&
                monster->Position().distance_to(enemy->Position()) <
                    monster->get_feel_enemy_who_just_hit_max_distance())
            {
              //  add_enemy(enemy);
                add_enemy(enemy, "hit_memory");

                bool const self_is_dog = !!smart_cast<const CAI_Dog*>(monster);
                if (self_is_dog)
                {
                    CMonsterSquad* const squad = monster_squad().get_squad(monster);
                    squad->set_home_in_danger();
                }
            }
        }
    }

    // XXX: monster doesn't react to sounds when Actor doesn't see him
    // and the distance to an Actor being calculated, instead of the actual enemy who made the sound
    // Probably this was made for optimization or for immersiveness
    // But this conflicts with the ALife idea
    if (monster->SoundMemory.IsRememberSound())
    {
        SoundElem sound;
        bool dangerous;
        monster->SoundMemory.GetSound(sound, dangerous);
        if (dangerous && Device.dwTimeGlobal < sound.time + 2000)
        {
            if (CEntityAlive const* enemy = smart_cast<CEntityAlive const*>(sound.who))
            {
                /*float const xz_dist = monster->Position().distance_to_xz(g_actor->Position());
                float const y_dist = _abs(monster->Position().y - g_actor->Position().y);

                if (monster->CCustomMonster::useful(&monster->memory().enemy(), enemy) && y_dist < 10 &&
                    xz_dist < monster->get_feel_enemy_who_made_sound_max_distance() &&
                    g_actor->memory().visual().visible_now(monster))*/

                const bool enemy_is_actor = smart_cast<const CActor*>(enemy) != nullptr;

//const float xz_dist =
//    monster->Position().distance_to_xz(enemy->Position());
//
//const float y_dist =
//    _abs(monster->Position().y - enemy->Position().y);
                const Fvector& perception_pos =
                    enemy_is_actor
                        ? sound.position
                        : enemy->Position();

                const float xz_dist =
                    monster->Position().distance_to_xz(perception_pos);

                const float y_dist =
                    _abs(monster->Position().y - perception_pos.y);

//if (monster->CCustomMonster::useful(&monster->memory().enemy(), enemy) &&
//    y_dist < 10.f &&
//    xz_dist < monster->get_feel_enemy_who_made_sound_max_distance() &&
//    (!enemy_is_actor ||
//        (g_actor && g_actor->memory().visual().visible_now(monster))))
//
//                {
const bool useful =
    monster->CCustomMonster::useful(
        &monster->memory().enemy(), enemy);

const bool height_ok = y_dist < 10.f;

const float sound_limit =
    monster->get_feel_enemy_who_made_sound_max_distance();

const bool range_ok = xz_dist < sound_limit;

//int actor_view = -1;
//
//if (useful && height_ok && range_ok && enemy_is_actor)
//{
//    actor_view = int(
//        g_actor &&
//        g_actor->memory().visual().visible_now(monster));
//}
//
//const bool accepted =
//    useful &&
//    height_ok &&
//    range_ok &&
//    (!enemy_is_actor || actor_view == 1);
const int actor_view = -1;

const bool accepted =
    useful &&
    height_ok &&
    range_ok;

if (enemy_is_actor &&
    ActorCombatLogEnabled() &&
    IsGameTypeSingle())
{
    const int result =
        !useful ? 1 :
        !height_ok ? 2 :
        !range_ok ? 3  : 0;
      //  actor_view != 1 ? 4 : 0;

    if (m_ac_sound_time != sound.time ||
        m_ac_sound_type != int(sound.type) ||
        m_ac_sound_result != result)
    {
        LPCSTR reason =
            result == 1 ? "not_useful" :
            result == 2 ? "height" :
            result == 3 ? "range" :
         //   result == 4 ? "actor_view_gate" :
            "accepted";

        Msg("[AC_SOUND] t=%u kind=mutant "
            "npc=%u name=%s species=%s enemy=%u "
            "sound_type=%d sound_time=%u "
            "sound_age=%u value=%d "
            "intensity=%.3f "
            "source_dist=%.3f sound_dist=%.3f "
            "height=%.3f limit=%.3f "
            "actor_view=%d accepted=%u reason=%s",
            Device.dwTimeGlobal,
            unsigned(monster->ID()),
            monster->cName().c_str(),
            monster->cNameSect().c_str(),
            unsigned(enemy->ID()),
            int(sound.type),
            sound.time,
            Device.dwTimeGlobal - sound.time,
            sound.value,
            sound.power,
         //   xz_dist,
            monster->Position().distance_to_xz(enemy->Position()),
            monster->Position().distance_to(sound.position),
            y_dist,
            sound_limit,
            actor_view,
            unsigned(accepted),
            reason);

        m_ac_sound_time = sound.time;
        m_ac_sound_type = int(sound.type);
        m_ac_sound_result = result;
    }
}

//if (accepted)
//{
//    add_enemy(enemy, "sound");
//               //     add_enemy(enemy);
                if (accepted)
                {
                    if (!enemy_is_actor)
                    {
                        add_enemy(enemy, "sound");
                    }
                    else if (sound.type != WEAPON_BULLET_RICOCHET)
                    {
                        if (monster->EnemyMan.see_enemy_now(enemy))
                        {
                            add_enemy(enemy, "visual_memory");
                        }
                        else
                        {
                            const auto it = m_objects.find(enemy);

                            if (it == m_objects.end() ||
                                it->second.time < sound.time)
                            {
                                const auto& graph = ai().level_graph();

                                if (graph.valid_vertex_position(sound.position))
                                {
                                    const u32 sound_vertex =
                                        graph.vertex_id(sound.position);

                                    if (graph.valid_vertex_id(sound_vertex))
                                    {
                                        add_enemy(
                                            enemy,
                                            sound.position,
                                            sound_vertex,
                                            sound.time,
                                            "sound");

                                        if (ActorCombatLogEnabled() &&
                                            IsGameTypeSingle())
                                        {
                                            Msg("[AC_SOUND_POS] t=%u "
                                                "kind=mutant npc=%u "
                                                "species=%s enemy=%u "
                                                "sound_time=%u "
                                                "sound_age=%u "
                                                "vertex=%u "
                                                "pos_x=%.3f "
                                                "pos_y=%.3f "
                                                "pos_z=%.3f "
                                                "actor_offset=%.3f",
                                                Device.dwTimeGlobal,
                                                unsigned(monster->ID()),
                                                monster->cNameSect().c_str(),
                                                unsigned(enemy->ID()),
                                                sound.time,
                                                Device.dwTimeGlobal - sound.time,
                                                sound_vertex,
                                                sound.position.x,
                                                sound.position.y,
                                                sound.position.z,
                                                sound.position.distance_to(
                                                    enemy->Position()));
                                        }
                                    }
                                }
                            }
                        }
                    }

                    bool const self_is_dog = !!smart_cast<const CAI_Dog*>(monster);
                    if (self_is_dog)
                    {
                        CMonsterSquad* const squad = monster_squad().get_squad(monster);
                        squad->set_home_in_danger();
                    }
                }
            }
        }
    }

    float const feel_enemy_max_distance = monster->get_feel_enemy_max_distance();

    for (const auto& enemy : objects)
    {
        const bool feel_enemy =
            monster->Position().distance_to(enemy->Position()) < feel_enemy_max_distance;

        if (feel_enemy || monster->memory().visual().visible_now(enemy))
          //  add_enemy(enemy);
            add_enemy(
    enemy,
    feel_enemy ? "proximity" : "visual_memory");
    }

    if (g_actor)
    {
        float const xz_dist = monster->Position().distance_to_xz(g_actor->Position());
        float const y_dist = _abs(monster->Position().y - g_actor->Position().y);

        if (xz_dist < feel_enemy_max_distance && y_dist < 10 && monster->memory().enemy().is_useful(g_actor) &&
            g_actor->memory().visual().visible_now(monster))
        {
          //  add_enemy(g_actor);
            add_enemy(g_actor, "actor_proximity");
        }
    }

    // удалить устаревших врагов
    remove_non_actual();

    // обновить опасность
    // XXX: review with below example
    // for (auto& [entity, memory] : m_objects)
    for (auto& it : m_objects)
    {
        const u8 relation_value = u8(monster->tfGetRelationType(it.first));
        const float dist = monster->Position().distance_to(it.second.position);
        it.second.danger = (1 + relation_value * relation_value * relation_value) / (1 + dist);
    }
}

//void CMonsterEnemyMemory::add_enemy(const CEntityAlive* enemy)
void CMonsterEnemyMemory::add_enemy(
    const CEntityAlive* enemy,
    LPCSTR source)
{
    SMonsterEnemy enemy_info
    {
        .position = enemy->Position(),
        .vertex = enemy->ai_location().level_vertex_id(),
        .time = Device.dwTimeGlobal,
        .danger = 0.f,
    };

    // XXX: review
    if (const auto it = m_objects.find(enemy); it != m_objects.end())
    {
        // обновить данные о враге
        it->second = enemy_info;
    }
    else
    {
        // добавить врага в список объектов
        m_objects.insert(std::make_pair(enemy, enemy_info));
        if (ActorCombatLogEnabled() &&
    IsGameTypeSingle() &&
    enemy == g_actor)
{
    Msg("[AC_DETECT] t=%u kind=mutant "
        "npc=%u name=%s species=%s enemy=%u "
        "source=%s phase=acquire dist=%.3f",
        Device.dwTimeGlobal,
        unsigned(monster->ID()),
        monster->cName().c_str(),
        monster->cNameSect().c_str(),
        unsigned(enemy->ID()),
        source,
        monster->Position().distance_to(enemy->Position()));
}
    }
}

//void CMonsterEnemyMemory::add_enemy(const CEntityAlive* enemy, const Fvector& pos, u32 vertex, u32 time)
void CMonsterEnemyMemory::add_enemy(
    const CEntityAlive* enemy,
    const Fvector& pos,
    u32 vertex,
    u32 time,
    LPCSTR source)
{
    SMonsterEnemy enemy_info
    {
        .position = pos,
        .vertex = vertex,
        .time = time,
        .danger = 0.f,
    };

    if (const auto it = m_objects.find(enemy); it != m_objects.end())
    {
        // обновить данные о враге
        if (it->second.time < enemy_info.time)
            it->second = enemy_info;
    }
    else
    {
        // добавить врага в список объектов
        m_objects.insert(std::make_pair(enemy, enemy_info));
        if (ActorCombatLogEnabled() &&
            IsGameTypeSingle() &&
            enemy == g_actor)
        {
            Msg("[AC_DETECT] t=%u kind=mutant "
                "npc=%u name=%s species=%s enemy=%u "
                "source=%s phase=acquire "
                "dist=%.3f memory_age=%u",
                Device.dwTimeGlobal,
                unsigned(monster->ID()),
                monster->cName().c_str(),
                monster->cNameSect().c_str(),
                unsigned(enemy->ID()),
                source,
                monster->Position().distance_to(pos),
                Device.dwTimeGlobal - time);
        }
    }
}

void CMonsterEnemyMemory::remove_non_actual()
{
    TTime cur_time = Device.dwTimeGlobal;

    // удалить 'старых' врагов и тех, расстояние до которых > 30м и др.
    for (ENEMIES_MAP_IT it = m_objects.begin(), nit; it != m_objects.end(); it = nit)
    {
        nit = it;
        ++nit;
        // проверить условия удаления
        if (!it->first || !it->first->g_Alive() || it->first->getDestroy() ||
            (it->second.time + time_memory < cur_time) || (it->first->g_Team() == monster->g_Team()) ||
            !monster->memory().enemy().is_useful(it->first))
        {
            m_objects.erase(it);
        }
    }
}

const CEntityAlive* CMonsterEnemyMemory::get_enemy()
{
    const auto it = find_best_enemy();
    if (it != m_objects.end())
        return it->first;
    return nullptr;
}

SMonsterEnemy CMonsterEnemyMemory::get_enemy_info()
{
    SMonsterEnemy ret_val;
    ret_val.time = 0;

    const auto it = find_best_enemy();
    if (it != m_objects.end())
        ret_val = it->second;

    return ret_val;
}

CMonsterEnemyMemory::ENEMIES_MAP_IT CMonsterEnemyMemory::find_best_enemy()
{
    auto it = m_objects.end();
    float max_value = 0.f;

    // find best at home first
    for (auto I = m_objects.begin(); I != m_objects.end(); ++I)
    {
        if (!monster->Home->at_home(I->second.position))
            continue;
        if (I->second.danger > max_value)
        {
            max_value = I->second.danger;
            it = I;
        }
    }

    // there is no best enemies at home
    if (it == m_objects.end())
    {
        // find any
        max_value = 0.f;
        for (auto I = m_objects.begin(); I != m_objects.end(); ++I)
        {
            if (I->second.danger > max_value)
            {
                max_value = I->second.danger;
                it = I;
            }
        }
    }

    return it;
}

void CMonsterEnemyMemory::remove_links(const IGameObject* O)
{
    if (monster)
        monster->EnemyMan.remove_links(O);

    for (auto I = m_objects.begin(); I != m_objects.end(); ++I)
    {
        if (I->first == O)
        {
            m_objects.erase(I);
            break;
        }
    }
}
