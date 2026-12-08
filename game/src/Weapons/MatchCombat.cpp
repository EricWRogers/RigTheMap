#include <Simulation.hpp>
#include <Player/MatchHealth.hpp>
#include <limits>

using namespace Canis;
using namespace Detail;

float Simulation::GeometryRay(Vec3 _origin, Vec3 _direction, float _distance, float _radius) const
{
    float nearest = _distance;
    if (worldRay)
    {
        auto query = [&](Vec3 _o) {
            float d = worldRay(_o, _direction, _distance);
            if (IsFinite(d) && d >= 0)
                nearest = Min(nearest, d);
            else
                nearest = 0;
        };
        query(_origin);
        if (_radius > 0)
        {
            Vec3 right = SafeNormalize(Cross(_direction, {0, 1, 0}));
            if (Length(right) < .1f)
                right = {1, 0, 0};
            Vec3 up = Cross(right, _direction);
            for (Vec3 offset : {right * _radius, right * (-_radius), up * _radius, up * (-_radius)})
                query(_origin + offset);
        }
    }
    for (const auto &b : blocks)
        nearest =
            Min(nearest, BlockRay(b, buildingRules[b.kind], _origin, _direction, nearest, _radius));
    return nearest;
}
Player *Simulation::RayPlayer(uint32_t _shooter, Vec3 _origin, Vec3 _direction, float &_distance,
                              float _radius)
{
    Player *target = nullptr;
    for (auto &[id, p] : players)
        if (id != _shooter && p.health > 0)
        {
            float hit = RayCapsule(_origin, _direction, p.position, _distance, _radius);
            if (hit < _distance)
            {
                _distance = hit;
                target = &p;
            }
        }
    return target;
}
void Simulation::RecordCombat(Player &_p, Vec3 _direction, float _distance, Player *_target,
                              CombatEventKind _kind, bool _startsShot)
{
    CombatEvent e;
    e.shooter = _p.id;
    e.weapon = _p.selected;
    e.kind = _kind;
    e.startsShot = _startsShot;
    e.origin = _p.position + Vec3{0, 1.5f, 0};
    e.direction = _direction;
    e.point = e.origin + _direction * _distance;
    if (_kind != CombatEventKind::HammerSwing && _kind != CombatEventKind::SharkLaunch)
    {
        if (_target)
        {
            e.hit = CombatHit::Player;
            e.target = _target->id;
            e.normal = SafeNormalize(_direction * -1.f);
        }
        else if (_distance < weaponRules[_p.selected].range - .0001f)
        {
            e.hit = CombatHit::World;
            e.normal = worldNormal ? SafeNormalize(worldNormal(e.origin, _direction, _distance + .02f))
                                   : _direction * -1.f;
            if (!IsFinite(e.normal.x) || !IsFinite(e.normal.y) || !IsFinite(e.normal.z) || Length(e.normal) < .1f)
                e.normal = _direction * -1.f;
            for (size_t i = 0; i < blocks.size(); ++i)
            {
                const auto &b = blocks[i];
                if (!buildingRules[b.kind].solid ||
                    Abs(BlockRay(b, buildingRules[b.kind], e.origin, _direction,
                                      weaponRules[_p.selected].range) -
                             _distance) > .001f)
                    continue;
                e.hit = CombatHit::Construction;
                e.target = std::uint32_t(i + 1);
                const auto &building = buildingRules[b.kind];
                Vec3 q = LocalPoint(b, building, e.point) - building.center, h = building.halfSize;
                float faces[3] = {Abs(Abs(q.x) - h.x), Abs(Abs(q.y) - h.y),
                                  Abs(Abs(q.z) - h.z)};
                int axis = int(std::min_element(faces, faces + 3) - faces);
                Vec3 n = axis == 0   ? Vec3{q.x < 0 ? -1.f : 1.f, 0, 0}
                         : axis == 1 ? Vec3{0, q.y < 0 ? -1.f : 1.f, 0}
                                     : Vec3{0, 0, q.z < 0 ? -1.f : 1.f};
                e.normal = BlockRotation(b, building) * n;
                break;
            }
        }
    }
    PushCombatEvent(e);
}

void Simulation::PushCombatEvent(CombatEvent _event)
{
    if (m_nextCombatSerial == std::numeric_limits<std::uint64_t>::max())
        return;
    _event.serial = m_nextCombatSerial++;
    _event.recordedAt = m_combatClock;
    if (combatEvents.size() >= maxCombatEvents)
        combatEvents.erase(combatEvents.begin());
    combatEvents.push_back(_event);
}
void Simulation::StrikeHammer(Player &_p)
{
    const auto &w = weaponRules[2];
    Vec3 origin = _p.position + Vec3{0, 1.5f, 0}, direction = Aim(_p.input.yaw, _p.input.pitch);
    float nearest = GeometryRay(origin, direction, w.range, .5f);
    auto *target = RayPlayer(_p.id, origin, direction, nearest, .5f);
    RecordCombat(_p, direction, nearest, target, CombatEventKind::HammerImpact);
    if (target)
        MatchHealth::Damage(*target, w.damage, phase, config, &_p);
    float ground =
        worldRay ? worldRay(origin, direction, 3) : ((direction.y < -.00001f) ? -origin.y / direction.y : 3);
    if (IsFinite(ground) && ground >= 0 && ground < 3)
    {
        _p.velocity = 12;
        _p.grounded = false;
        Vec3 planar = SafeNormalize(Vec3{direction.x, 0, direction.z});
        _p.position = _p.position + planar * (12.f / 60);
    }
}
void Simulation::Shoot(Player &_p)
{
    const auto &w = weaponRules[_p.selected];
    if (_p.selected == 2)
    {
        if (_p.weapon.cooldown > 0 || _p.weapon.reload > 0)
            return;
        _p.weapon.cooldown = w.interval;
        _p.hammerWindup = hammerImpactSeconds;
        RecordCombat(_p, Aim(_p.input.yaw, _p.input.pitch), w.range, nullptr, CombatEventKind::HammerSwing);
        return;
    }
    if (_p.selected == 1 && projectiles.size() >= 256)
        return;
    if (!_p.weapon.Fire(w.interval))
        return;
    if (_p.weapon.ammo == 0)
        Reload(_p);

    Vec3 origin = _p.position + Vec3{0, 1.5f, 0}, direction = Aim(_p.input.yaw, _p.input.pitch);
    if (_p.selected == 1)
    {
        Projectile missile;
        missile.owner = _p.id;
        missile.position = origin;
        missile.direction = direction;
        float best = .5235987756f;
        for (auto &[id, v] : players)
            if (id != _p.id && v.health > 0)
            {
                Vec3 delta = v.position + Vec3{0, 1, 0} - origin;
                float distance = Length(delta);
                if (distance < .001f || distance > 30)
                    continue;
                float angle = Acos(Clamp(Dot(direction, SafeNormalize(delta)), -1.f, 1.f));
                if (angle < best)
                {
                    best = angle;
                    missile.target = id;
                }
            }
        projectiles.push_back(missile);
        RecordCombat(_p, direction, 0.f, nullptr, CombatEventKind::SharkLaunch, true);
        return;
    }
    if (_p.selected == 3)
    {
        Vec3 recoil = direction * -15.f;
        _p.knockback = {recoil.x, 0, recoil.z};
        if (recoil.y > 0)
        {
            _p.velocity = recoil.y;
            _p.grounded = false;
        }
    }
    int rays = _p.selected == 3 ? 7 : 1;
    for (int i = 0; i < rays; ++i)
    {
        Vec3 ray = direction;
        if (_p.selected == 3)
        {
            auto randomOffset = [&]() { return float(m_random()) / float(std::mt19937::max()) - .5f; };
            Vec3 right{Cos(_p.input.yaw), 0, Sin(_p.input.yaw)}, up = Cross(right, direction);
            ray = SafeNormalize(direction * 10.f + right * randomOffset() + up * randomOffset());
        }
        float nearest = GeometryRay(origin, ray, w.range);
        auto *target = RayPlayer(_p.id, origin, ray, nearest);
        RecordCombat(_p, ray, nearest, target, CombatEventKind::Shot, i == 0);
        if (!target || target->team == _p.team)
            continue;
        float amount = w.damage;
        if (_p.selected == 3)
        {
            amount *= 1 - .8f * Clamp((nearest - 10) / 30, 0.f, 1.f);
            Vec3 force = target->position - _p.position;
            force.y = 2;
            target->knockback = SafeNormalize(force) * 30.f;
        }
        MatchHealth::Damage(*target, amount, phase, config, &_p);
    }
}

bool Simulation::Reload(Player &_player)
{
    const auto &weapon = weaponRules[_player.selected];
    return phase == Phase::Fight && _player.weapon.BeginReload(weapon.reload, weapon.magazine);
}

bool Simulation::SelectWeapon(Player &_player, int _weapon)
{
    if (_weapon < 0 || _weapon >= int(weaponRules.size()) ||
        (phase == Phase::Build ? _weapon != buildWeapon :
                                (_weapon != _player.primary && _weapon != pistolWeapon)))
        return false;
    if (_weapon == _player.selected)
        return true;

    _player.ammoBank[_player.selected] = _player.weapon.ammo;
    _player.selected = _weapon;
    _player.weapon.ammo = _player.ammoBank[_weapon];
    _player.weapon.reload = 0;
    _player.hammerWindup = 0;
    return true;
}

void Simulation::UpdateWeapon(Player &_player, float _dt)
{
    _player.weapon.Tick(_dt, weaponRules[_player.selected].magazine);
    if (_player.hammerWindup > 0)
    {
        _player.hammerWindup = Max(0.f, _player.hammerWindup - _dt);
        if (_player.hammerWindup == 0 && _player.selected == 2 && phase == Phase::Fight)
            StrikeHammer(_player);
    }
    if (phase == Phase::Fight && _player.input.fire)
        Shoot(_player);
}
