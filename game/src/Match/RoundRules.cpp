#include <Simulation.hpp>
#include <algorithm>

using namespace Canis;
using namespace Detail;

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

void Simulation::UpdateRound(float _dt)
{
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
}

bool Simulation::SetReady(Player &_player, bool _ready)
{
    if (phase != Phase::Lobby)
        return false;
    _player.ready = _ready;
    return true;
}

bool Simulation::SelectTeam(Player &_player, int _team)
{
    if (phase != Phase::Lobby || _team < 0 || _team > 1 || _player.team == _team)
        return false;
    _player.team = _team;
    const auto teammates = std::ranges::count_if(players, [&](const auto &_entry) {
        return _entry.first != _player.id && _entry.second.team == _team;
    });
    _player.spawnLane = int(teammates);
    _player.ready = _player.id == 1;
    Spawn(_player);
    return true;
}

bool Simulation::ReturnToLobby(std::uint32_t _sender)
{
    if (_sender != 1)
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

bool Simulation::StartMatch(std::uint32_t _sender)
{
    if (_sender != 1 || phase != Phase::Lobby || players.empty())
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
