#pragma once

#include "ai_monster_defs.h"

class CBaseMonster;

class CMonsterEnemyMemory
{
    CBaseMonster* monster{};
    TTime time_memory{ 15000 };

    using ENEMIES_MAP = xr_map<const CEntityAlive*, SMonsterEnemy>;
    using ENEMIES_MAP_IT = ENEMIES_MAP::iterator;

    ENEMIES_MAP m_objects;
    // Actor perception diagnostics.
u32 m_ac_sound_time{u32(-1)};
int m_ac_sound_type{-1};
int m_ac_sound_result{-1};
public:
    CMonsterEnemyMemory() = default;

    void init_external(CBaseMonster* M, const TTime mem_time)
    {
        monster = M;
        time_memory = mem_time;
    }

    void update();

    // -----------------------------------------------------
    const CEntityAlive* get_enemy();
    SMonsterEnemy get_enemy_info();
    auto get_enemies_count() const { return m_objects.size(); }
    const ENEMIES_MAP& get_memory() { return m_objects; }
  //  void clear() { m_objects.clear(); }
    void clear()
{
    m_objects.clear();

    m_ac_sound_time = u32(-1);
    m_ac_sound_type = -1;
    m_ac_sound_result = -1;
}
    void remove_links(const IGameObject* O);

  //  void add_enemy(const CEntityAlive* enemy);
    void add_enemy(
    const CEntityAlive* enemy,
    LPCSTR source = "external");
    //void add_enemy(const CEntityAlive* enemy, const Fvector& pos, u32 vertex, u32 time);
    void add_enemy(
    const CEntityAlive* enemy,
    const Fvector& pos,
    u32 vertex,
    u32 time,
    LPCSTR source = "transferred");

private:
    void remove_non_actual();

    ENEMIES_MAP_IT find_best_enemy();
};
