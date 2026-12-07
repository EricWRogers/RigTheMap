#include <Simulation.hpp>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

using namespace Canis;
using namespace Detail;

namespace
{
constexpr std::size_t snapshotByteLimit = 65536;
constexpr std::size_t networkEffectByteLimit = 4096;
constexpr std::size_t networkPlacementBatch = 8;
constexpr double networkEffectSeconds = .20;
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
