#include <Simulation.hpp>
#include <MatchDirector.hpp>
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
    if (!players.erase(_id))
        return;
    std::erase_if(projectiles, [_id](const auto &_missile) { return _missile.owner == _id; });
    for (auto &missile : projectiles)
        if (missile.target == _id)
            missile.target = 0;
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

void MatchDirector::OnPlayersLeft(Simulation &_match)
{
    if (_match.phase != Phase::Build && _match.phase != Phase::Fight)
        return;

    bool present[2] = {};
    for (const auto &[id, player] : _match.players)
        present[player.team] = true;

    if (present[0] && present[1])
        return;

    // Preserve the earned round score. A winner with fewer than two round
    // wins is a forfeit in the existing snapshot format.
    _match.winner = present[0] ? 0 : present[1] ? 1 : -1;
    _match.phase = Phase::Over;
    _match.remaining = 0;
    _match.projectiles.clear();
}

void MatchDirector::CheckWinner(Simulation &_match)
{
    bool alive[2] = {};
    for (auto &[id, p] : _match.players)
        if (p.lives > 0)
            alive[p.team] = true;
    if (alive[0] && alive[1])
        return;
    _match.winner = -1;
    if (alive[0] || alive[1])
    {
        _match.winner = alive[0] ? 0 : 1;
        if (++_match.wins[_match.winner] >= 2)
        {
            _match.phase = Phase::Over;
            return;
        }
        ++_match.round;
    }
    // Simultaneous elimination replays the round and preserves the built map.
    _match.phase = Phase::Build;
    _match.remaining = _match.config.buildSeconds;
    _match.projectiles.clear();
    _match.ResetPlayers();
}

void MatchDirector::AdvanceBuild(Simulation &_match, float _dt)
{
    if (_match.phase == Phase::Build)
    {
        if (_match.players.size() > 1)
            _match.remaining -= _dt;
        if (_match.remaining <= 0)
        {
            _match.remaining = 0;
            _match.phase = Phase::Fight;
            _match.ResetPlayers();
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

bool MatchDirector::ReturnToLobby(Simulation &_match, std::uint32_t _sender)
{
    if (_sender != 1)
        return false;
    _match.phase = Phase::Lobby;
    _match.blocks.clear();
    _match.projectiles.clear();
    _match.combatEvents.clear();
    _match.round = 1;
    _match.wins[0] = _match.wins[1] = 0;
    _match.winner = -1;
    _match.ResetPlayers();
    return true;
}

bool MatchDirector::Start(Simulation &_match, std::uint32_t _sender)
{
    if (_sender != 1 || _match.phase != Phase::Lobby || _match.players.empty())
        return false;

    bool teams[2] = {};
    for (const auto &[id, player] : _match.players)
    {
        if (!player.ready)
            return false;
        teams[player.team] = true;
    }
    if (_match.players.size() > 1 && (!teams[0] || !teams[1]))
        return false;

    _match.combatEvents.clear();
    _match.phase = Phase::Build;
    _match.ResetPlayers();
    _match.remaining = _match.config.buildSeconds;
    return true;
}
