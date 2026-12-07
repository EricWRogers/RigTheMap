#include <Simulation.hpp>
#include <Player/MatchHealth.hpp>

using namespace Canis;
using namespace Detail;

void Simulation::UpdateProjectiles(float _dt)
{
    for (auto it = projectiles.begin(); it != projectiles.end();)
    {
        auto &missile = *it;
        if (missile.target)
        {
            auto target = players.find(missile.target);
            if (target == players.end() || target->second.health <= 0)
                missile.target = 0;
            else
            {
                Vec3 desired = SafeNormalize(target->second.position + Vec3{0, 1, 0} - missile.position);
                float angle = Acos(Clamp(Dot(missile.direction, desired), -1.f, 1.f)),
                      step = 2.094395102f * _dt;
                if (angle <= step)
                    missile.direction = desired;
                else if (angle > .000001f)
                {
                    Vec3 tangent = SafeNormalize(desired - missile.direction * Cos(angle));
                    missile.direction =
                        SafeNormalize(missile.direction * Cos(step) + tangent * Sin(step));
                }
            }
        }
        float travel = 10 * _dt, nearest = GeometryRay(missile.position, missile.direction, travel, .2f);
        auto *target = RayPlayer(missile.owner, missile.position, missile.direction, nearest, .2f);
        missile.lifetime -= _dt;
        if (target || nearest < travel || missile.lifetime <= 0)
        {
            auto owner = players.find(missile.owner);
            const bool hitPlayer = target && owner != players.end() && owner->second.team != target->team &&
                                   phase == Phase::Fight;
            if (hitPlayer)
            {
                MatchHealth::Damage(*target, weaponRules[1].damage, phase, config, &owner->second);
                target->blind = target->health > 0 ? 3.f : 0.f;
            }
            if (hitPlayer || (!target && nearest < travel))
            {
                CombatEvent impact;
                impact.kind = CombatEventKind::SharkImpact;
                impact.shooter = missile.owner;
                impact.weapon = 1;
                impact.hit = hitPlayer ? CombatHit::Player : CombatHit::World;
                impact.target = hitPlayer ? target->id : 0;
                impact.origin = missile.position;
                impact.direction = missile.direction;
                impact.point = missile.position + missile.direction * nearest;
                impact.normal = -missile.direction;
                PushCombatEvent(impact);
            }
            it = projectiles.erase(it);
        }
        else
        {
            missile.position = missile.position + missile.direction * travel;
            ++it;
        }
    }
}
