#pragma once

// Runtime-only profile. The actor, Gauss and multiplayer retain their original paths.
class IGameObject;
struct SHit;
namespace OnlineCombat
{
struct Profile
{
    bool enabled = false;
    bool log = false;
    float reference_dps = 0.05f;
    float random = 0.20f;
    float impulse = 90.f;
    float ap = 0.32f;
    float armor = 0.30f;
    float hit_fraction = 0.40f;
    float health_hit_part = 0.90f;
    float dispersion = 0.95f;
    float range = 200.f;
    float speed = 350.f;
    float air = 1.75f; // multiplier of SP air-resistance coefficient
    float reload_pistol = 2.f;
    float reload_shotgun = 3.f;
    float reload_rifle = 2.5f;
    float reload_machinegun = 5.f;
    float monster_period = 1.f;
    float special_period = 0.5f;
    float explosive_period = 3.f;
    float max_hit = 0.20f;
};
const Profile& profile();
bool eligible(const IGameObject* attacker, const IGameObject* target);
float attack_power(float period, float& factor);
void prepare_attack_hit(SHit& hit, const IGameObject* attacker, const IGameObject* target,
    float period, float exposure = 1.f);
void prepare_received_hit(SHit& hit, IGameObject* target);
}
