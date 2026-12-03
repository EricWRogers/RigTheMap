#include <Canis/Debug.hpp>
#include <Canis/Window.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/Runtime.hpp>
#include <sstream>

namespace RigTheMap
{
using namespace Canis;

void Runtime::StartPractice(bool _build)
{
    SaveConnectionFields();
    if (m_loadedPath != MapPath(m_selectedMap) || m_app.scene.GetPath() != m_loadedPath)
    {
        m_pendingPractice = _build ? 1 : 0;
        LoadMap();
        return;
    }
    auto fail = [&](const char *_error) {
        m_menu = true;
        m_message = _error;
    };
    Simulation candidate;
    ApplyTuning(candidate);
    // Use exactly the same authoritative name validator as connect(), before
    // touching the live network session or simulation.
    if (!candidate.Add(1, m_connection.playerName))
    {
        fail("Name: 1-24 printable characters, no | , ;");
        return;
    }
    if (!candidate.Add(2, "Practice bot"))
    {
        fail("Could not create practice players");
        return;
    }
    auto config = m_game.state.config;
    candidate.config = config;
    candidate.ConfigureMap(maps[m_selectedMap].name);
    ReadTeamSpawns(candidate);
    if (!candidate.Action(2, "ready", "1") || !candidate.Action(1, "ready", "1"))
    {
        fail("Could not ready practice players");
        return;
    }
    candidate.config.buildSeconds = _build ? config.buildSeconds : .05f;
    if (!candidate.Action(1, "start", ""))
    {
        fail("Could not start practice match");
        return;
    }
    candidate.config.buildSeconds = config.buildSeconds;
    // Commit only a completely initialized match; every failure above preserves
    // the active session, roster and practice counters.
    m_game.net.Disconnect();
    m_game.Reset();
    m_game.state = std::move(candidate);
    WireWorld();
    m_practice = true;
    m_networkSession = false;
    const auto blueSpawn = m_game.state.players.at(1).position;
    const auto greenSpawn = m_game.state.players.at(2).position;
    const Vec3 aboveFeet{0, .5f, 0};
    const Vec3 down{0, -1, 0};
    m_practiceFloor = Ray(blueSpawn + aboveFeet, down, 6.f) < 6.f &&
                      Ray(greenSpawn + aboveFeet, down, 6.f) < 6.f;
    const auto betweenTeams = greenSpawn - blueSpawn;
    const float distance = Length(betweenTeams);
    m_practiceSight = distance > 0 &&
                      Ray(blueSpawn + Vec3{0, 1.5f, 0}, betweenTeams / distance, distance) >= distance;
    OpenScreen(Screen::Gameplay);
    m_yaw = m_pitch = 0;
    m_practicePhase = -1;
    m_practiceTime = m_localMovement = m_botMovement = m_localDamage = 0;
    m_localShots = m_localReloads = m_localRespawns = 0;
    m_message = "LOCAL: F7 combat reset | F9 build reset | F2/F3 cycle primary | 1/2 slots | R reload";
}
void Runtime::CyclePracticeWeapon(int _direction)
{
    if (!m_practice || m_game.state.phase != Phase::Fight || !m_game.state.players.count(1))
        return;
    auto &p = m_game.state.players.at(1);
    if (p.health <= 0)
        return;
    // Offline loadout selection only. The same weapon action enforces switching,
    // magazine banking and reload cancellation; no network grant path exists.
    int weapon = p.primary;
    for (int step = 0; step < primaryWeaponCount; ++step)
    {
        weapon = (weapon + _direction + primaryWeaponCount) % primaryWeaponCount;
        if (m_game.state.config.PrimaryEnabled(weapon))
        {
            p.primary = weapon;
            m_game.state.Action(1, "weapon", std::to_string(weapon));
            return;
        }
    }
}
void Runtime::PracticeTick(float _dt)
{
    using namespace Detail;
    auto &state = m_game.state;
    if (state.players.size() != 2)
        return;
    if (m_practicePhase != int(state.phase))
    {
        m_practicePhase = int(state.phase);
        if (state.phase == Phase::Fight)
            m_practiceTime = 0;
    }
    m_practiceTime += _dt;
    auto before = state.players;
    auto &bot = state.players.at(2);
    const auto &local = state.players.at(1);
    if (bot.health > 0)
    {
        Vec3 target = local.position - bot.position;
        float angle = Atan2(target.x, -target.z);
        // Patrol toward/away from the player, always through normal movement.
        float forward = (Fmod(m_practiceTime, 2.f) < 1.f ? .45f : -.45f);
        float distance = Length(target);
        // Keep return fire useful at patrol distance even when the random
        // primary is a melee/spread weapon. Use the ordinary secondary slot.
        if (state.phase == Phase::Fight && distance > 5 && bot.selected != 4)
            state.Action(2, "slot", "1");
        if (distance < 5)
            forward = -.45f;
        if (distance > 10)
            forward = .45f;
        bool fire =
            state.phase == Phase::Fight && m_practiceTime > 12 && Fmod(m_practiceTime, 3.f) < .3f;
        std::ostringstream intent;
        intent << forward << " 0 " << angle << " 0 " << fire << " 0 0";
        state.Action(2, "input", intent.str());
        if (bot.weapon.ammo == 0)
            state.Action(2, "reload", "");
    }
    state.Tick(_dt);
    for (const auto &[id, p] : state.players)
    {
        const auto &old = before.at(id);
        float moved = Length(p.position - old.position);
        if (old.health > 0 && p.health > 0)
        {
            if (id == 1)
                m_localMovement += moved;
            else
                m_botMovement += moved;
        }
        if (id == 1 && p.selected == old.selected)
        {
            if (p.weapon.ammo < old.weapon.ammo)
                m_localShots += old.weapon.ammo - p.weapon.ammo;
            if (old.weapon.reload > 0 && p.weapon.reload <= 0 && p.weapon.ammo > old.weapon.ammo)
                ++m_localReloads;
        }
        if (id == 2)
        {
            if (p.health < old.health)
                m_localDamage += old.health - p.health;
            if (old.health <= 0 && p.health > 0)
                ++m_localRespawns;
        }
    }
}

} // namespace RigTheMap
