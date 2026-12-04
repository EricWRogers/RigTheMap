#include <Maps.hpp>
#include <Simulation.hpp>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
using namespace Detail;
using namespace Canis;

namespace
{
constexpr std::size_t snapshotByteLimit = 65536;
constexpr std::size_t networkEffectByteLimit = 4096;
constexpr std::size_t networkPlacementBatch = 8;
constexpr double networkEffectSeconds = .20;

// Counters persist across matches; preserve normal awards without signed overflow.
void AddStat(int &_value, int _amount)
{
    _value = _value > std::numeric_limits<int>::max() - _amount ? std::numeric_limits<int>::max()
                                                                : _value + _amount;
}
template <class... T> bool Parse(const std::string &_s, T &..._values)
{
    std::istringstream in(_s);
    if (!(in >> ... >> _values))
        return false;
    in >> std::ws;
    return in.eof();
}
} // namespace
void Simulation::Spawn(Player &_p)
{
    auto &points = spawns[_p.team];
    _p.position = points.empty() ? Vec3{} : points[size_t(_p.spawnLane) % points.size()];
    _p.selected = buildWeapon;
    if (phase != Phase::Build)
    {
        std::array<int, primaryWeaponCount> eligible;
        int count = 0;
        for (int weapon = 0; weapon < primaryWeaponCount; ++weapon)
            if (config.PrimaryEnabled(weapon))
                eligible[count++] = weapon;
        _p.selected = count > 0 ? eligible[m_random() % count] : pistolWeapon;
    }
    _p.grounded = true;
    _p.velocity = 0;
    _p.health = 100;
    _p.respawn = 0;
    _p.blind = 0;
    _p.hammerWindup = 0;
    _p.input = {};
    _p.input.yaw = _p.team == 0 ? 0 : 3.14159265f;
    _p.weapon = {weaponRules[_p.selected].magazine, 0, 0};
    for (int n = 0; n < 6; ++n)
        _p.ammoBank[n] = weaponRules[n].magazine;
    _p.primary = _p.selected;
}
bool Simulation::ConfigureMap(std::string_view _name)
{
    if (phase != Phase::Lobby)
        return false;
    const auto map = std::ranges::find(maps, _name, &Map::name);
    if (map == maps.end())
        return false;
    for (std::size_t team = 0; team < spawns.size(); ++team)
        spawns[team].assign(map->teamSpawns[team].begin(), map->teamSpawns[team].end());
    mapName = _name;
    for (auto &[id, p] : players)
        Spawn(p);
    return true;
}
bool Simulation::Add(uint32_t _id, const std::string &_name)
{
    if (!_id || players.size() >= 32 || players.count(_id) || _name.empty() || _name.size() > 24 ||
        phase != Phase::Lobby)
        return false;
    for (unsigned char c : _name)
        if (c < 32 || c > 126 || c == '|' || c == ',' || c == ';')
            return false;
    int n[2] = {};
    for (auto &[k, p] : players)
        ++n[p.team];
    Player p;
    p.id = _id;
    p.name = _name;
    p.team = n[0] <= n[1] ? 0 : 1;
    for (const auto &[otherId, other] : players)
        if (other.team == p.team && other.spawnLane == 0)
            p.spawnLane = 1;
    p.ready = _id == 1;
    Spawn(p);
    players.emplace(_id, p);
    return true;
}
void Simulation::Remove(uint32_t _id)
{
    players.erase(_id);
    if (phase == Phase::Fight)
        CheckWinner();
}
void Simulation::ResetPlayers()
{
    for (auto &[id, p] : players)
    {
        p.lives = config.lives;
        p.builds = config.builds;
        Spawn(p);
    }
}
bool Simulation::Action(uint32_t _sender, const std::string &_a, const std::string &_data)
{
    if (_data.size() > 160 || _a.size() > 16 || !players.count(_sender))
        return false;
    auto &p = players.at(_sender);
    if (_a == "ready")
    {
        if (phase != Phase::Lobby || (_data != "0" && _data != "1"))
            return false;
        p.ready = _data == "1";
        return true;
    }
    if (_a == "team")
    {
        int team;
        if (phase != Phase::Lobby || !Parse(_data, team) || team < 0 || team > 1 || p.team == team)
            return false;
        p.team = team;
        const auto teammates = std::ranges::count_if(players, [&](const auto &_entry) {
            return _entry.first != p.id && _entry.second.team == p.team;
        });
        p.spawnLane = int(teammates);
        p.ready = p.id == 1;
        Spawn(p);
        return true;
    }
    if (_a == "return")
    {
        if (_sender != 1 || !_data.empty())
            return false;
        phase = Phase::Lobby;
        blocks.clear();
        projectiles.clear();
        combatEvents.clear();
        round = 1;
        wins[0] = wins[1] = 0;
        winner = -1;
        ResetPlayers();
        return true;
    }
    if (_a == "start")
    {
        if (_sender != 1 || phase != Phase::Lobby || players.empty() || !_data.empty())
            return false;
        bool teams[2] = {};
        for (const auto &[id, player] : players)
        {
            if (!player.ready)
                return false;
            teams[player.team] = true;
        }
        if (players.size() > 1 && (!teams[0] || !teams[1]))
            return false;
        combatEvents.clear();
        phase = Phase::Build;
        ResetPlayers();
        remaining = config.buildSeconds;
        return true;
    }
    if (phase != Phase::Build && phase != Phase::Fight)
        return false;
    if (p.health <= 0)
        return false;
    if (_a == "input")
    {
        MoveIntent i;
        int f, j, s;
        if (!Parse(_data, i.forward, i.strafe, i.yaw, i.pitch, f, j, s) || !IsFinite(i.forward) ||
            !IsFinite(i.strafe) || !IsFinite(i.yaw) || !IsFinite(i.pitch) || Abs(i.forward) > 1 ||
            Abs(i.strafe) > 1 || Abs(i.yaw) > 6.284f || Abs(i.pitch) > 1.5f || f < 0 ||
            f > 1 || j < 0 || j > 1 || s < 0 || s > 1)
            return false;
        i.fire = f;
        i.jump = j;
        i.sprint = s;
        p.input = i;
        return true;
    }
    if (_a == "reload")
    {
        return _data.empty() && phase == Phase::Fight &&
               p.weapon.BeginReload(weaponRules[p.selected].reload, weaponRules[p.selected].magazine);
    }
    if (_a == "weapon")
    {
        int n;
        if (!Parse(_data, n) || n < 0 || n >= int(weaponRules.size()) ||
            (phase == Phase::Build ? n != 5 : (n != p.primary && n != 4)))
            return false;
        if (n == p.selected)
            return true;
        p.ammoBank[p.selected] = p.weapon.ammo;
        p.selected = n;
        p.weapon.ammo = p.ammoBank[n];
        p.weapon.reload = 0;
        p.hammerWindup = 0;
        return true;
    }
    if (_a == "building" || _a == "scroll" || _a == "rotate")
    {
        int value;
        if (phase != Phase::Build || !Parse(_data, value))
            return false;
        if (_a == "building")
        {
            if (value < 0 || value > 6)
                return false;
            p.building = value;
        }
        else
        {
            if (value < -1 || value > 1)
                return false;
            if (_a == "scroll")
                p.building = (p.building + value + 7) % 7;
            else
                p.rotateDirection = value;
        }
        return true;
    }
    if (_a == "slot")
    {
        int n;
        if (!Parse(_data, n) || n < 0 || n > 1 || (phase == Phase::Build && n == 1))
            return false;
        return Action(_sender, "weapon", std::to_string(n == 0 ? p.primary : 4));
    }
    if (_a == "place")
    {
        if (phase != Phase::Build || p.selected != 5 || p.builds <= 0 || blocks.size() >= 512 ||
            p.weapon.cooldown > 0 || p.weapon.reload > 0 || p.weapon.ammo <= 0)
            return false;
        auto placement = PreviewPlacement(p);
        if (!_data.empty())
        {
            int kind;
            Vec3 requested(0);
            if (!Parse(_data, kind, requested.x, requested.y, requested.z))
            {
                requested.y = 0;
                if (!Parse(_data, kind, requested.x, requested.z))
                    return false;
            }
            if (kind < 0 || kind >= int(buildings.size()))
                return false;
            const Vec3 origin = p.position + Vec3(0, 1.5f, 0);
            const Vec3 delta = requested - origin;
            const float distance = Length(delta);
            if (!IsFinite(distance) || distance < .001f || distance > weaponRules[5].range)
                return false;
            placement = ResolvePlacement(p, kind, origin, delta / distance, distance);
        }
        if (!placement)
            return false;
        blocks.push_back(*placement);
        --p.builds;
        --p.weapon.ammo;
        p.weapon.cooldown = weaponRules[5].interval;
        return true;
    }
    return false;
}
std::optional<Block> Simulation::PreviewPlacement(const Player &_player) const
{
    if (phase != Phase::Build || _player.health <= 0 || _player.selected != 5 || _player.builds <= 0 ||
        blocks.size() >= 512 || _player.weapon.ammo <= 0)
        return std::nullopt;
    return ResolvePlacement(_player, _player.building, _player.position + Vec3(0, 1.5f, 0),
                            Aim(_player.input.yaw, _player.input.pitch), std::nullopt);
}

std::optional<Block> Simulation::ResolvePlacement(const Player &_player, int _kind, Vec3 _origin,
                                                  Vec3 _direction,
                                                  std::optional<float> _requestedDistance) const
{
    const float range = weaponRules[5].range;
    float nearest = worldRay ? worldRay(_origin, _direction, range) : range;
    if (!worldRay && _direction.y < -.00001f)
        nearest = Min(range, -_origin.y / _direction.y);
    if (!IsFinite(nearest) || nearest < 0 || nearest >= range ||
        (_requestedDistance && Abs(nearest - *_requestedDistance) > .25f))
        return std::nullopt;

    Vec3 normal(0, 1, 0);
    if (buildingRules[_kind].rotatesToSurface && worldNormal)
        normal = SafeNormalize(worldNormal(_origin, _direction, nearest + .02f), normal);
    for (const auto &block : blocks)
    {
        const float distance = BlockRay(block, buildingRules[block.kind], _origin, _direction, nearest);
        if (distance < nearest)
        {
            nearest = distance;
            normal = BlockRotation(block, buildingRules[block.kind]) * Vec3(0, 1, 0);
        }
    }
    const Vec3 hit = _origin + _direction * nearest + normal * .1f;
    Block result;
    result.owner = _player.id;
    result.kind = _kind;
    result.rotation = _player.placementRotation;
    result.x = hit.x;
    result.y = hit.y;
    result.z = hit.z;
    result.normal = normal;
    return result;
}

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
void Simulation::Damage(Player &_target, float _amount, Player *_attacker)
{
    if (_target.health <= 0 || _amount <= 0 ||
        (_attacker && (phase != Phase::Fight || _target.team == _attacker->team)))
        return;
    _target.health = Max(0.f, _target.health - _amount);
    if (_target.health > 0)
        return;
    AddStat(_target.deaths, 1);
    AddStat(_target.points, 3);
    if (phase == Phase::Fight)
        --_target.lives;
    else
        _target.lives = config.lives;
    _target.respawn = config.respawnSeconds;
    _target.input = {};
    _target.hammerWindup = 0;
    if (_attacker)
    {
        AddStat(_attacker->kills, 1);
        AddStat(_attacker->points, 6);
    }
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
        Damage(*target, w.damage, &_p);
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
    else if (!_p.weapon.Fire(w.interval))
        return;
    Vec3 origin = _p.position + Vec3{0, 1.5f, 0}, direction = Aim(_p.input.yaw, _p.input.pitch);
    if (_p.selected == 1)
    {
        if (projectiles.size() >= 256)
            return;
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
        Damage(*target, amount, &_p);
    }
}
void Simulation::CheckWinner()
{
    bool alive[2] = {};
    for (auto &[id, p] : players)
        if (p.lives > 0)
            alive[p.team] = true;
    if (alive[0] && alive[1])
        return;
    winner = -1;
    if (alive[0] || alive[1])
    {
        winner = alive[0] ? 0 : 1;
        if (++wins[winner] >= 2)
        {
            phase = Phase::Over;
            return;
        }
        ++round;
    }
    // Simultaneous elimination replays the round and preserves the built map.
    phase = Phase::Build;
    remaining = config.buildSeconds;
    projectiles.clear();
    ResetPlayers();
}
Player::Surface Simulation::SurfaceAt(const Player &_player) const
{
    Surface surface = _player.surface;
    for (const auto &b : blocks)
    {
        const auto &building = buildingRules[b.kind];
        Vec3 q = LocalPoint(b, building, _player.position) - building.center, h = building.halfSize;
        if (Abs(q.x) < h.x + .5f && Abs(q.z) < h.z + .5f && Abs(q.y - h.y) < .5f)
        {
            if (b.kind == 0)
                surface = Surface::Slippery;
            if (b.kind == 3)
                surface = Surface::Bouncy;
            if (b.kind == 4)
                surface = Surface::Spikey;
        }
    }
    return surface;
}

void Simulation::MovePlayer(Player &_player, Player::Surface _surface, float _dt) const
{
    const auto old = _player.position;
    if (_surface == Surface::Bouncy && _player.grounded && _player.velocity <= 0)
    {
        _player.velocity = Sqrt(25 * -.6f * movement.gravity);
        _player.grounded = false;
    }
    Move(_player.position, _player.velocity, _player.input, _dt, movement, !worldMove, _player.grounded);
    Vec3 delta = _player.position - old;
    if (_surface == Surface::Sticky)
    {
        delta.x *= .15f;
        delta.z *= .15f;
    }
    if (_surface == Surface::Slippery)
    {
        // Keep ice momentum in units of displacement per original 60 Hz step.
        const float stepScale = _dt * 60.f;
        const Vec3 planar = Vec3{delta.x, 0, delta.z} / stepScale;
        if (Dot(_player.slippery, _player.slippery) < .0001f)
            _player.slippery = planar * 2.2f;
        constexpr float retention = .989f;
        const float decay = Pow(retention, stepScale);
        const float traction = .05f * (1.f - decay) / (1.f - retention);
        _player.slippery = _player.slippery * decay + planar * traction;
        delta.x = _player.slippery.x * stepScale;
        delta.z = _player.slippery.z * stepScale;
    }
    else if (_surface != Surface::Sticky)
        _player.slippery = {};
    _player.position = old + delta + _player.knockback * _dt;
    _player.knockback = _player.knockback * Exp(-8 * _dt);
    if (Dot(_player.knockback, _player.knockback) < .01f)
        _player.knockback = {};
    Vec3 proposed = _player.position;
    if (worldMove)
    {
        Vec3 resolved = worldMove(old, proposed);
        if (IsFinite(resolved.x) && IsFinite(resolved.y) && IsFinite(resolved.z))
            _player.position = resolved;
        else
            _player.position = old;
        _player.grounded = _player.velocity <= 0 && _player.position.y > proposed.y + .00001f;
        // Collision correction is not a launch impulse (notably on upward steps).
        // Preserve intentional jump velocity when the resolver leaves Y unchanged.
        if (Abs(_player.position.y - proposed.y) > .00001f)
            _player.velocity = 0;
    }
    else
        _player.grounded = _player.position.y <= .001f;
}

void Simulation::ResolveBlock(Player &_player, const Block &_block, Vec3 _old) const
{
    if (Overlaps(_block, buildingRules[_block.kind], _player.position))
    {
        const auto &building = buildingRules[_block.kind];
        const float top = _block.y + building.halfSize.y + building.center.y;
        if (_player.velocity <= 0 && _old.y >= top - .25f)
        {
            _player.position.y = top;
            _player.velocity = 0;
            _player.grounded = true;
        }
        else
        {
            _player.position.x = _old.x;
            _player.position.z = _old.z;
        }
    }
}

void Simulation::PredictMovement(Player &_player, float _dt) const
{
    const auto old = _player.position;
    MovePlayer(_player, SurfaceAt(_player), _dt);
    for (const auto &block : blocks)
        ResolveBlock(_player, block, old);
}

void Simulation::Tick(float _dt)
{
    if (!IsFinite(_dt) || _dt <= 0 || _dt > .1f)
        return;
    m_combatClock += _dt;
    if (phase == Phase::Lobby || phase == Phase::Over)
        return;
    if (phase == Phase::Build)
    {
        if (players.size() > 1)
            remaining -= _dt;
        if (remaining <= 0)
        {
            remaining = 0;
            phase = Phase::Fight;
            ResetPlayers();
        }
    }
    for (auto &[id, p] : players)
    {
        if (p.health <= 0)
        {
            if (p.lives > 0)
            {
                p.respawn -= _dt;
                if (p.respawn <= 0)
                    Spawn(p);
            }
            continue;
        }
        if (p.position.y < -10)
        {
            p.health = 0;
            AddStat(p.deaths, 1);
            AddStat(p.points, 3);
            if (phase == Phase::Fight)
                --p.lives;
            else
                p.lives = config.lives;
            p.respawn = config.respawnSeconds;
            p.input = {};
            continue;
        }
        auto old = p.position;
        const auto surface = SurfaceAt(p);
        if (surface == Surface::Spikey && phase == Phase::Fight)
        {
            p.health = Max(0.f, p.health - 60.f * _dt);
            if (p.health == 0)
            {
                AddStat(p.deaths, 1);
                AddStat(p.points, 3);
                --p.lives;
                p.respawn = config.respawnSeconds;
                p.input = {};
                continue;
            }
        }
        p.blind = Max(0.f, p.blind - _dt);
        MovePlayer(p, surface, _dt);
        for (auto &b : blocks)
        {
            if (b.kind == 5 && b.pickupAvailable && p.health < 100)
            {
                Vec3 pickup{b.x - .023f, b.y + .1035f, b.z + .025f};
                Vec3 closest = p.position;
                closest.y = Clamp(pickup.y, p.position.y + .5f, p.position.y + 1.5f);
                if (Length(closest - pickup) < 1.3f)
                {
                    p.health = Min(100.f, p.health + 40);
                    b.pickupAvailable = false;
                }
            }
            ResolveBlock(p, b, old);
        }
        p.placementRotation = Remainder(p.placementRotation + p.rotateDirection * 70 * _dt, 360.f);
        p.weapon.Tick(_dt, weaponRules[p.selected].magazine);
        if (p.hammerWindup > 0)
        {
            p.hammerWindup = Max(0.f, p.hammerWindup - _dt);
            if (p.hammerWindup == 0 && p.selected == 2 && phase == Phase::Fight)
                StrikeHammer(p);
        }
        if (phase == Phase::Fight && p.input.fire)
            Shoot(p);
    }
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
                Damage(*target, weaponRules[1].damage, &owner->second);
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
    if (phase == Phase::Fight)
        CheckWinner();
}
std::string Simulation::Snapshot() const
{
    return EncodeSnapshot(combatEvents, snapshotByteLimit);
}

std::string Simulation::NetworkSnapshot(PlacementSnapshot _placements) const
{
    // Give effect packets time to survive a short loss burst without carrying
    // old combat into every snapshot of the following build phase.
    const auto first = std::ranges::lower_bound(combatEvents, m_combatClock - networkEffectSeconds,
                                                {}, &CombatEvent::recordedAt);
    return EncodeSnapshot(std::span<const CombatEvent>(first, combatEvents.end()), networkEffectByteLimit,
                          _placements);
}

std::string Simulation::EncodeSnapshot(std::span<const CombatEvent> _events, std::size_t _maxEffectBytes,
                                       PlacementSnapshot _placements) const
{
    const bool incremental = _placements.epoch != 0;
    if (_placements.firstPlacement > blocks.size() || (!incremental && _placements.firstPlacement != 0))
        return {};
    const auto lastPlacement = incremental
        ? Min(blocks.size(), _placements.firstPlacement + networkPlacementBatch)
        : blocks.size();
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << std::setprecision(std::numeric_limits<float>::max_digits10) << (incremental ? 5 : 4)
      << ' ' << int(phase) << ' ' << round
      << ' ' << wins[0] << ' ' << wins[1] << ' ' << winner << ' ' << remaining << ' ' << players.size()
      << ' ';
    auto vector = [&](Vec3 _v) { o << _v.x << ' ' << _v.y << ' ' << _v.z << ' '; };
    for (auto &[id, p] : players)
    {
        o << id << ' ' << std::quoted(p.name) << ' ' << p.team << ' ' << p.health << ' ' << p.lives << ' '
          << p.kills << ' ' << p.deaths << ' ' << p.builds << ' ' << p.points << ' ' << p.selected << ' '
          << p.ready << ' ';
        vector(p.position);
        o << p.input.yaw << ' ' << p.input.pitch << ' ' << p.weapon.ammo << ' ' << p.weapon.reload << ' '
          << p.respawn << ' ' << p.primary << ' ' << p.building << ' ' << p.rotateDirection << ' '
          << p.placementRotation << ' ' << p.spawnLane << ' ' << p.grounded << ' ' << int(p.surface) << ' ';
        vector(p.knockback);
        vector(p.slippery);
        o << p.blind << ' ' << p.velocity << ' ' << p.input.forward << ' ' << p.input.strafe << ' '
          << p.input.fire << ' ' << p.input.jump << ' ' << p.input.sprint << ' ' << p.weapon.cooldown << ' '
          << p.hammerWindup << ' ';
        for (int ammo : p.ammoBank)
            o << ammo << ' ';
    }
    o << blocks.size() << ' ';
    if (incremental)
    {
        o << _placements.epoch << ' ' << _placements.firstPlacement << ' ' << lastPlacement << ' ';
        if (!blocks.empty())
        {
            for (const auto &block : blocks)
                o << (block.pickupAvailable ? '1' : '0');
            o << ' ';
        }
    }
    for (std::size_t i = _placements.firstPlacement; i < lastPlacement; ++i)
    {
        const auto &b = blocks[i];
        o << b.owner << ' ' << b.kind << ' ' << b.x << ' ' << b.z << ' ' << b.y << ' ' << b.rotation << ' ';
        vector(b.normal);
        if (!incremental)
            o << b.pickupAvailable << ' ';
    }
    o << projectiles.size() << ' ';
    for (auto &p : projectiles)
    {
        o << p.owner << ' ' << p.target << ' ';
        vector(p.position);
        vector(p.direction);
        o << p.lifetime << ' ';
    }
    // Cosmetic history may be trimmed under the wire budget; gameplay state never is.
    const auto base = o.str();
    const auto serial = std::to_string(m_nextCombatSerial) + " ";
    std::vector<std::string> effects;
    std::size_t effectBytes = 0;
    for (auto it = _events.rbegin(); it != _events.rend(); ++it)
    {
        const auto &e = *it;
        std::ostringstream v;
        v.imbue(std::locale::classic());
        v << std::setprecision(std::numeric_limits<float>::max_digits10);
        v << e.serial << ' ' << e.shooter << ' ' << e.target << ' ' << e.weapon << ' ' << int(e.kind) << ' '
          << int(e.hit) << ' ' << e.startsShot << ' ';
        for (auto point : {e.origin, e.direction, e.point, e.normal})
            v << point.x << ' ' << point.y << ' ' << point.z << ' ';
        auto encoded = v.str();
        const auto nextBytes = effectBytes + encoded.size();
        if (nextBytes > _maxEffectBytes ||
            base.size() + serial.size() + std::to_string(effects.size() + 1).size() + 1 + nextBytes >
                snapshotByteLimit)
            break;
        effectBytes = nextBytes;
        effects.push_back(std::move(encoded));
    }
    auto encoded = base + serial + std::to_string(effects.size()) + " ";
    encoded.reserve(encoded.size() + effectBytes);
    for (auto it = effects.rbegin(); it != effects.rend(); ++it)
        encoded += *it;
    return encoded.size() <= snapshotByteLimit ? encoded : std::string{};
}
bool Simulation::Restore(const std::string &_data, PlacementSnapshot *_placements)
{
    if (_data.size() > snapshotByteLimit)
        return false;
    Simulation next;
    std::istringstream in(_data);
    in.imbue(std::locale::classic());
    auto bounded = [](float _value, float _low, float _high) {
        return IsFinite(_value) && _value >= _low && _value <= _high;
    };
    auto vector = [&](Vec3 &_v, float _limit) {
        return bool(in >> _v.x >> _v.y >> _v.z) && bounded(_v.x, -_limit, _limit) &&
               bounded(_v.y, -_limit, _limit) && bounded(_v.z, -_limit, _limit);
    };
    int version, ph;
    size_t count;
    if (!(in >> version >> ph >> next.round >> next.wins[0] >> next.wins[1] >> next.winner >>
          next.remaining >> count) ||
        (version != 4 && (version != 5 || !_placements)) || ph < 0 || ph > 3 || count > 32 ||
        next.round < 1 || next.round > 3 ||
        next.wins[0] < 0 || next.wins[0] > 2 || next.wins[1] < 0 || next.wins[1] > 2 || next.winner < -1 ||
        next.winner > 1 || !bounded(next.remaining, 0, 120))
        return false;
    next.phase = Phase(ph);
    for (size_t n = 0; n < count; ++n)
    {
        Player p;
        int surface;
        if (!(in >> p.id >> std::quoted(p.name) >> p.team >> p.health >> p.lives >> p.kills >> p.deaths >>
              p.builds >> p.points >> p.selected >> p.ready) ||
            !vector(p.position, 100000) ||
            !(in >> p.input.yaw >> p.input.pitch >> p.weapon.ammo >> p.weapon.reload >> p.respawn >>
              p.primary >> p.building >> p.rotateDirection >> p.placementRotation >> p.spawnLane >>
              p.grounded >> surface) ||
            !vector(p.knockback, 100000) || !vector(p.slippery, 100000) ||
            !(in >> p.blind >> p.velocity >> p.input.forward >> p.input.strafe >> p.input.fire >>
              p.input.jump >> p.input.sprint >> p.weapon.cooldown >> p.hammerWindup))
            return false;
        if (!p.id || next.players.count(p.id) || p.name.empty() || p.name.size() > 24 || p.team < 0 ||
            p.team > 1 || !bounded(p.health, 0, 100) || p.lives < 0 || p.lives > RulesConfig::maxLives ||
            p.kills < 0 || p.deaths < 0 || p.builds < 0 || p.builds > RulesConfig::maxBuilds ||
            p.points < 0 || p.selected < 0 || p.selected >= int(weaponRules.size()) || p.primary < 0 ||
            p.primary >= int(weaponRules.size()) || p.building < 0 || p.building > 6 ||
            p.rotateDirection < -1 || p.rotateDirection > 1 || p.spawnLane < 0 || p.spawnLane > 31 ||
            surface < 0 || surface > int(Surface::Spikey) || p.weapon.ammo < 0 ||
            p.weapon.ammo > weaponRules[p.selected].magazine || !bounded(p.input.yaw, -6.284f, 6.284f) ||
            !bounded(p.input.pitch, -1.5f, 1.5f) || !bounded(p.input.forward, -1, 1) ||
            !bounded(p.input.strafe, -1, 1) || !bounded(p.placementRotation, -180, 180) ||
            !bounded(p.blind, 0, 3) || !bounded(p.velocity, -100000, 100000) ||
            !bounded(p.weapon.cooldown, 0, 100) || !bounded(p.weapon.reload, 0, 100) ||
            !bounded(p.respawn, 0, 100) || !bounded(p.hammerWindup, 0, hammerImpactSeconds) ||
            (p.hammerWindup > 0 && p.selected != 2))
            return false;
        for (unsigned char c : p.name)
            if (c < 32 || c > 126 || c == '|' || c == ',' || c == ';')
                return false;
        for (size_t i = 0; i < weaponRules.size(); ++i)
            if (!(in >> p.ammoBank[i]) || p.ammoBank[i] < 0 || p.ammoBank[i] > weaponRules[i].magazine)
                return false;
        p.surface = Surface(surface);
        next.players.emplace(p.id, p);
    }
    if (!(in >> count) || count > 512)
        return false;
    const auto blockCount = count;
    PlacementSnapshot placements;
    placements.totalPlacements = blockCount;
    std::string pickupFlags;
    auto lastPlacement = blockCount;
    if (version == 5)
    {
        if (!(in >> placements.epoch >> placements.firstPlacement >> lastPlacement) || !placements.epoch ||
            placements.epoch < _placements->epoch || placements.firstPlacement > lastPlacement ||
            lastPlacement > count || lastPlacement - placements.firstPlacement > networkPlacementBatch ||
            placements.firstPlacement > (placements.epoch == _placements->epoch ? blocks.size() : 0) ||
            (count && (!(in >> pickupFlags) || pickupFlags.size() != count ||
                       pickupFlags.find_first_not_of("01") != std::string::npos)))
            return false;
        if (placements.epoch == _placements->epoch)
            next.blocks.assign(blocks.begin(), blocks.begin() + Min(blocks.size(), blockCount));
        next.blocks.reserve(Max(next.blocks.size(), lastPlacement));
    }
    for (std::size_t n = placements.firstPlacement; n < lastPlacement; ++n)
    {
        Block b;
        if (!(in >> b.owner >> b.kind >> b.x >> b.z >> b.y >> b.rotation) || b.kind < 0 || b.kind > 6 ||
            !bounded(b.x, -100000, 100000) || !bounded(b.y, -100000, 100000) ||
            !bounded(b.z, -100000, 100000) || !bounded(b.rotation, -180, 180) || !vector(b.normal, 1) ||
            (version == 4 && !(in >> b.pickupAvailable)))
            return false;
        if (n == next.blocks.size())
            next.blocks.push_back(b);
    }
    if (version == 5)
        for (std::size_t n = 0; n < next.blocks.size(); ++n)
            next.blocks[n].pickupAvailable = pickupFlags[n] == '1';
    if (!(in >> count) || count > 256)
        return false;
    for (size_t n = 0; n < count; ++n)
    {
        Projectile p;
        if (!(in >> p.owner >> p.target) || !vector(p.position, 100000) || !vector(p.direction, 1) ||
            !(in >> p.lifetime) || !bounded(p.lifetime, 0, 5))
            return false;
        next.projectiles.push_back(p);
    }
    if (!(in >> next.m_nextCombatSerial >> count) || next.m_nextCombatSerial == 0 || count > maxCombatEvents)
        return false;
    std::uint64_t previousSerial = 0;
    for (size_t n = 0; n < count; ++n)
    {
        CombatEvent e;
        int kind, hit;
        if (!(in >> e.serial >> e.shooter >> e.target >> e.weapon >> kind >> hit >> e.startsShot) ||
            !vector(e.origin, 200000) || !vector(e.direction, 1.001f) || !vector(e.point, 200000) ||
            !vector(e.normal, 1.001f) || e.serial <= previousSerial || e.serial >= next.m_nextCombatSerial ||
            !e.shooter || e.weapon < 0 || e.weapon > 4 || kind < 0 ||
            kind > int(CombatEventKind::SharkImpact) || hit < 0 || hit > 3 ||
            Abs(Length(e.direction) - 1) > .01f || (kind == 0 && (e.weapon == 1 || e.weapon == 2)) ||
            ((kind == 1 || kind == 2) && e.weapon != 2) || ((kind == 3 || kind == 4) && e.weapon != 1) ||
            ((kind == 1 || kind == 3) && hit != 0) || (e.startsShot && kind != 0 && kind != 3) ||
            ((hit == 0 || hit == 1) && e.target != 0) || ((hit == 2 || hit == 3) && e.target == 0) ||
            (hit == 3 && e.target > blockCount) ||
            ((hit == 1 || hit == 3) && Abs(Length(e.normal) - 1) > .01f))
            return false;
        e.kind = CombatEventKind(kind);
        e.hit = CombatHit(hit);
        e.recordedAt = m_combatClock;
        previousSerial = e.serial;
        next.combatEvents.push_back(e);
    }
    in >> std::ws;
    if (!in.eof())
        return false;
    players = std::move(next.players);
    blocks = std::move(next.blocks);
    projectiles = std::move(next.projectiles);
    combatEvents = std::move(next.combatEvents);
    m_nextCombatSerial = next.m_nextCombatSerial;
    phase = next.phase;
    round = next.round;
    wins[0] = next.wins[0];
    wins[1] = next.wins[1];
    winner = next.winner;
    remaining = next.remaining;
    if (_placements)
        *_placements = placements;
    return true;
}
