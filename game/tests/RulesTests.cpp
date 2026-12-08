#include <Canis/App.hpp>
#include <Canis/Components.hpp>
#include <Canis/Editor.hpp>
#include <Canis/NetworkPrefabSet.hpp>
#include <Construction/HealthPickup.hpp>
#include <Construction/ConstructionTool.hpp>
#include <Player/PlayerController.hpp>
#include <Simulation.hpp>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#define CHECK(x)                                                                                             \
    do                                                                                                       \
    {                                                                                                        \
        if (!(x))                                                                                            \
            throw std::runtime_error(std::string(__func__) + ": " + #x);                                     \
    } while (0)
void registry()
{
    CHECK(weapons.size() == 6);
    CHECK(weapons[0].damage == 15 && weapons[0].interval == .25f && weapons[0].magazine == 30);
    CHECK(weapons[1].damage == 25 && weapons[1].interval == 2 && weapons[1].reload == 3);
    CHECK(weapons[2].damage == 35 && weapons[2].interval == .6f && weapons[2].magazine == 0);
    CHECK(weapons[3].damage == 5 && weapons[3].range == 40 && weapons[3].magazine == 3);
    CHECK(weapons[4].damage == 20 && weapons[4].magazine == 6 && weapons[4].reload == 1.25f);
    CHECK(weapons[5].range == 1000 && weapons[5].magazine == 1000 && weapons[5].reload == .01f);
}
void advance(Simulation &s, float seconds)
{
    for (int i = 0; i < int(seconds * 60 + .5f); ++i)
        s.Tick(1.f / 60);
}
void rounds()
{
    Simulation s;
    CHECK(s.Add(1, "Host"));
    CHECK(s.Action(1, "start", ""));
    CHECK(s.players.at(1).selected == 5);
    advance(s, 1);
    CHECK(s.remaining == 40);
    CHECK(s.Action(1, "return", ""));
    for (unsigned id = 2; id <= 32; ++id)
        CHECK(s.Add(id, "Player"));
    CHECK(!s.Add(33, "Overflow"));
    for (unsigned id = 2; id <= 32; ++id)
        CHECK(s.Action(id, "ready", "1"));
    CHECK(s.Action(1, "start", ""));
    auto &p = s.players.at(1);
    p.position.y = -11;
    s.Tick(.01f);
    CHECK(p.health == 0 && p.lives == 3 && p.deaths == 1);
    advance(s, 5.1f);
    CHECK(p.health == 100);
    CHECK(p.selected == 5);
    advance(s, 35);
    CHECK(s.phase == Phase::Fight);
    CHECK(p.selected >= 0 && p.selected <= 3);
    p.position.y = -11;
    s.Tick(.01f);
    CHECK(p.lives == 2 && p.health == 0);
    advance(s, 5.1f);
    CHECK(p.health == 100 && p.lives == 2);
    for (auto &[id, v] : s.players)
        if (v.team == 1)
            v.lives = 0;
    s.Tick(.01f);
    CHECK(s.wins[0] == 1 && s.phase == Phase::Build && s.round == 2);
    CHECK(p.lives == 3 && p.selected == 5);
    advance(s, 40.1f);
    for (auto &[id, v] : s.players)
        if (v.team == 1)
            v.lives = 0;
    s.Tick(.01f);
    CHECK(s.phase == Phase::Over && s.wins[0] == 2);
}
void ReplayTiedRound()
{
    Simulation match;
    CHECK(match.Add(1, "Host"));
    CHECK(match.Add(2, "Guest"));
    CHECK(match.Action(2, "team", "0"));
    CHECK(match.Action(2, "ready", "1"));
    CHECK(!match.Action(1, "start", ""));
    CHECK(match.Action(2, "team", "1"));
    CHECK(!match.players.at(2).ready);
    CHECK(match.Action(2, "ready", "1"));
    match.config.buildSeconds = .1f;
    CHECK(match.Action(1, "start", ""));
    advance(match, .2f);
    CHECK(match.phase == Phase::Fight);
    match.players.at(1).lives = 0;
    match.players.at(2).lives = 0;
    match.Tick(.01f);
    CHECK(match.phase == Phase::Build && match.round == 1);
    CHECK(match.wins[0] == 0 && match.wins[1] == 0);
    CHECK(match.players.at(1).lives == 3 && match.players.at(2).lives == 3);
}
void PrimaryWeaponPool()
{
    for (unsigned pool : {0u, 1u << 3, (1u << 1) | (1u << 2)})
    {
        Simulation match;
        match.config.buildSeconds = .05f;
        CHECK(match.Add(1, "Host"));
        CHECK(match.Add(2, "Guest"));
        CHECK(match.Action(2, "ready", "1"));
        match.config.primaryWeapons = pool;
        CHECK(match.Action(1, "start", ""));
        CHECK(match.players.at(1).selected == buildWeapon);
        match.Tick(.05f);
        CHECK(match.phase == Phase::Fight);
        for (auto &[id, player] : match.players)
        {
            for (int spawn = 0; spawn < 4; ++spawn)
            {
                CHECK(player.selected == player.primary);
                CHECK(pool ? match.config.PrimaryEnabled(player.primary) : player.primary == pistolWeapon);
                CHECK(!match.Action(id, "weapon", "0"));
                player.health = 0;
                player.respawn = .01f;
                match.Tick(.02f);
            }
            CHECK(match.Action(id, "slot", "1"));
            CHECK(player.selected == pistolWeapon);
        }
        Simulation guest;
        CHECK(guest.Restore(match.Snapshot()));
        CHECK(guest.players.at(2).primary == match.players.at(2).primary);
    }
}
void inventory()
{
    Simulation s;
    s.Add(1, "A");
    s.Add(2, "B");
    s.Action(2, "ready", "1");
    s.Action(1, "start", "");
    CHECK(!s.Action(1, "weapon", "0"));
    advance(s, 40.1f);
    auto &p = s.players.at(1);
    int primary = p.selected;
    CHECK(s.Action(1, "weapon", "4"));
    CHECK(p.weapon.ammo == 6);
    p.weapon.ammo = 2;
    CHECK(s.Action(1, "reload", ""));
    CHECK(s.Action(1, "weapon", std::to_string(primary)));
    CHECK(p.weapon.reload == 0);
    CHECK(s.Action(1, "weapon", "4"));
    CHECK(p.weapon.ammo == 2);
    CHECK(!s.Action(1, "weapon", std::to_string((primary + 1) % 4)));
    CHECK(s.Action(1, "reload", ""));
    advance(s, 1.3f);
    CHECK(p.weapon.ammo == 6);
    p.position = {0, 0, 0};
    p.input.forward = .3f;
    advance(s, .1f);
    CHECK(p.position.z == 0);
    p.input.forward = 1;
    p.input.strafe = 1;
    advance(s, 1);
    CHECK(std::abs(std::hypot(p.position.x, p.position.z) - 4.7f) < .01f);
}
void geometryMovement()
{
    Simulation s;
    s.Add(1, "A");
    s.Action(1, "start", "");
    auto &p = s.players.at(1);
    CHECK(p.position == maps.front().teamSpawns[0][0]);
    s.worldMove = [](Vec3, Vec3 q) { return q; };
    p.position = {0, 2, 0};
    advance(s, .6f);
    CHECK(p.position.y < 0);
    s.worldMove = [](Vec3, Vec3 q) {
        q.y = std::max(3.f, q.y);
        q.x = std::min(1.f, q.x);
        return q;
    };
    p.position = {0, 3, 0};
    p.velocity = 0;
    p.input.strafe = 1;
    advance(s, 1);
    CHECK(p.position.x == 1 && p.position.y == 3 && p.velocity == 0);
    p.input.jump = true;
    s.Tick(.02f);
    CHECK(p.position.y > 3);
}
void upwardStep()
{
    Simulation s;
    s.Add(1, "A");
    s.Action(1, "start", "");
    auto &p = s.players.at(1);
    p.position = {0, 0, 0};
    p.input.strafe = 1;
    s.worldMove = [](Vec3, Vec3 q) {
        q.y = std::max(.25f, q.y);
        return q;
    };
    s.Tick(.02f);
    CHECK(p.position.y == .25f);
    CHECK(p.grounded);
    CHECK(p.velocity == 0);
    s.Tick(.02f);
    CHECK(p.position.y == .25f && p.grounded && p.velocity == 0);
    p.input.jump = true;
    s.Tick(.02f);
    CHECK(p.position.y > .25f && !p.grounded);
    CHECK(std::abs(p.velocity - (std::sqrt(43.2f) - .36f)) < .0001f);
    // A ceiling correction cancels upward motion, but does not ground the player.
    s.worldMove = [](Vec3, Vec3 q) {
        q.y = std::min(.4f, q.y);
        return q;
    };
    s.Tick(.02f);
    CHECK(p.position.y == .4f && !p.grounded && p.velocity == 0);
}
void MapRotation()
{
    Simulation s;
    CHECK(!s.ConfigureMap("bogus"));
    CHECK(s.ConfigureMap("Farm"));
    CHECK(s.Add(1, "A"));
    CHECK(s.players.at(1).position.x == -51 && s.players.at(1).position.y == 8 &&
          s.players.at(1).position.z == -16.6f);
    CHECK(s.ConfigureMap("IFestMap1"));
    CHECK(s.players.at(1).position.z == 61.2f);
    CHECK(s.ConfigureMap("JoshScene"));
    CHECK(s.players.at(1).position.x == 18);
    s.Seed(27);
    Simulation t;
    t.Seed(27);
    s.spawns = t.spawns;
    s.Add(2, "B");
    t.Add(1, "A");
    t.Add(2, "B");
    s.Action(2, "ready", "1");
    t.Action(2, "ready", "1");
    s.Action(1, "start", "");
    t.Action(1, "start", "");
    advance(s, 41);
    advance(t, 41);
    CHECK(s.players.at(1).primary == t.players.at(1).primary);
    CHECK(!s.ConfigureMap("GameScene"));
}
void construction()
{
    for (int kind = 0; kind < 7; ++kind)
    {
        Simulation s;
        s.Add(1, "A");
        s.Action(1, "start", "");
        auto &p = s.players.at(1);
        CHECK(s.Action(1, "building", std::to_string(kind)));
        CHECK(s.Action(1, "rotate", "1"));
        advance(s, 1);
        CHECK(std::abs(p.placementRotation - 70) < .01f);
        CHECK(s.Action(1, "rotate", "0"));
        CHECK(s.Action(1, "place", std::to_string(kind) + " 0 0"));
        CHECK(s.blocks.size() == 1 && s.blocks[0].kind == kind && p.builds == 2 && p.points == 10);
        CHECK(!s.Action(1, "place", std::to_string(kind) + " 0 0"));
        advance(s, 1.1f);
        CHECK(s.Action(1, "place", std::to_string(kind) + " 0 0"));
        CHECK(p.builds == 1);
        advance(s, 1.1f);
        CHECK(s.Action(1, "place", std::to_string(kind) + " 0 0"));
        advance(s, 1.1f);
        CHECK(!s.Action(1, "place", std::to_string(kind) + " 0 0"));
    }
    Simulation s;
    s.Add(1, "A");
    s.Add(2, "B");
    s.Action(2, "ready", "1");
    s.Action(1, "start", "");
    CHECK(s.Action(1, "scroll", "-1"));
    CHECK(s.players.at(1).building == 6);
    CHECK(s.Action(1, "scroll", "1"));
    CHECK(s.players.at(1).building == 0);
    CHECK(!s.Action(1, "building", "7"));
    CHECK(!s.Action(1, "place", "0 nan 0"));
    s.players.at(1).position = {0, 0, 0};
    s.players.at(1).input.pitch = -1;
    CHECK(s.Action(1, "place", ""));
    advance(s, 41);
    CHECK(s.blocks.size() == 1);
    for (auto &[id, p] : s.players)
        if (p.team == 1)
            p.lives = 0;
    s.Tick(.01f);
    CHECK(s.blocks.size() == 1);
}
void surfaces()
{
    using Surface = Detail::Surface;
    Simulation s;
    s.Add(1, "A");
    s.Add(2, "B");
    s.Action(2, "ready", "1");
    s.Action(1, "start", "");
    auto &p = s.players.at(1);
    p.position = {};
    p.input.forward = 1;
    p.surface = Surface::Sticky;
    s.Tick(.1f);
    CHECK(std::abs(p.position.z + .0705f) < .0001f);
    p.position = {};
    p.surface = Surface::Slippery;
    auto faster = s;
    s.Tick(1.f / 60.f);
    faster.Tick(1.f / 120.f);
    faster.Tick(1.f / 120.f);
    constexpr float planar = .47f / 6;
    CHECK(std::abs(p.position.z + (planar * 2.2f * .989f + planar * .05f)) < .0001f);
    CHECK(std::abs(faster.players.at(1).position.z - p.position.z) < .001f);
    p.surface = Surface::Bouncy;
    p.position = {};
    p.velocity = 0;
    s.Tick(.01f);
    CHECK(p.velocity > 16 && p.position.y > 0);
    p.surface = Surface::Spikey;
    p.position = {};
    p.velocity = 0;
    s.Tick(.01f);
    CHECK(p.health == 100);
    s.phase = Phase::Fight;
    s.Tick(1.f / 120.f);
    CHECK(p.health == 99.5f);
    s.Tick(1.f / 120.f);
    CHECK(p.health == 99);
    p.surface = Surface::Normal;
    p.knockback = {10, 0, 0};
    p.input = {};
    p.position = {};
    s.Tick(.1f);
    CHECK(p.position.x > 0 && p.knockback.x < 5);
    Block Pack;
    Pack.kind = 5;
    s.blocks = {Pack};
    p.position = {};
    p.health = 100;
    s.Tick(.01f);
    CHECK(s.blocks[0].pickupAvailable);
    p.health = 30;
    s.Tick(.01f);
    CHECK(p.health == 70 && !s.blocks[0].pickupAvailable);
    p.health = 90;
    s.blocks[0].pickupAvailable = true;
    s.Tick(.01f);
    CHECK(p.health == 100);
}
Simulation duel(int weapon, float distance = 3)
{
    Simulation s;
    s.Add(1, "A");
    s.Add(2, "B");
    s.phase = Phase::Fight;
    auto &p = s.players.at(1);
    auto &t = s.players.at(2);
    p.position = {0, 0, 0};
    t.position = {0, 0, -distance};
    p.primary = p.selected = weapon;
    p.input = {};
    p.input.fire = true;
    p.weapon = {weapons[weapon].magazine, 0, 0};
    return s;
}
void combat()
{
    auto rifle = duel(0);
    rifle.Tick(.01f);
    CHECK(rifle.players.at(2).health == 85);
    advance(rifle, .2f);
    CHECK(rifle.players.at(2).health == 85);
    advance(rifle, .1f);
    CHECK(rifle.players.at(2).health == 70);
    auto hammer = duel(2, 1.8f);
    hammer.Tick(.01f);
    CHECK(hammer.players.at(2).health == 100);
    CHECK(hammer.players.at(1).weapon.ammo == 0);
    advance(hammer, .23f);
    CHECK(hammer.players.at(2).health == 65);
    advance(hammer, .58f);
    CHECK(hammer.players.at(2).health == 65);
    advance(hammer, .04f);
    CHECK(hammer.players.at(2).health == 30);
    auto shotgun = duel(3);
    shotgun.Seed(1);
    shotgun.Tick(.01f);
    CHECK(shotgun.players.at(2).health == 65);
    CHECK(Detail::Length(shotgun.players.at(1).knockback) > 14);
    CHECK(Detail::Length(shotgun.players.at(2).knockback) > 25);
    auto six = duel(4);
    six.Tick(.01f);
    CHECK(six.players.at(2).health == 80);
    for (int w : {0, 2, 3, 4})
    {
        auto wall = duel(w, 1.8f);
        wall.worldRay = [](Vec3, Vec3, float) { return .1f; };
        wall.Tick(.01f);
        CHECK(wall.players.at(2).health == 100);
    }
    auto friendly = duel(0);
    friendly.players.at(2).team = 0;
    friendly.Tick(.01f);
    CHECK(friendly.players.at(2).health == 100);
    auto kill = duel(0);
    advance(kill, 1.6f);
    CHECK(kill.players.at(2).health == 0 && kill.players.at(2).lives == 2);
    CHECK(kill.players.at(1).kills == 1 && kill.players.at(1).points == 16);
    CHECK(kill.players.at(2).points == 13);
    auto launch = duel(2);
    launch.worldRay = [](Vec3, Vec3, float max) { return std::min(2.f, max); };
    launch.players.at(1).input.pitch = -1;
    launch.Tick(.01f);
    advance(launch, .23f);
    CHECK(launch.players.at(1).velocity > 11 && launch.players.at(1).velocity <= 12);
}
void sharks()
{
    auto s = duel(1, 5);
    s.Tick(.01f);
    CHECK(s.players.at(2).health == 100 && s.projectiles.size() == 1);
    CHECK(s.projectiles[0].target == 2);
    s.players.at(1).input.fire = false;
    advance(s, .6f);
    CHECK(s.players.at(2).health == 75 && s.players.at(2).blind > 2.8f && s.projectiles.empty());
    auto wall = duel(1, 5);
    wall.worldRay = [](Vec3 o, Vec3 d, float range) {
        float hit = (-1 - o.z) / d.z;
        return hit >= 0 ? std::min(hit, range) : range;
    };
    wall.Tick(.01f);
    wall.players.at(1).input.fire = false;
    advance(wall, 1);
    CHECK(wall.players.at(2).health == 100 && wall.projectiles.empty());
    auto friendly = duel(1, 5);
    friendly.Add(3, "C"); // add is lobby-only; third player below is trusted test fixture.
    Player teammate;
    teammate.id = 3;
    teammate.team = 0;
    teammate.position = {0, .5f, -3};
    friendly.players.emplace(3, teammate);
    friendly.Tick(.01f);
    CHECK(friendly.projectiles[0].target == 3);
    friendly.players.at(1).input.fire = false;
    advance(friendly, .5f);
    CHECK(friendly.players.at(3).health == 100 && friendly.players.at(2).health == 100);
    auto expire = duel(1, 60);
    expire.Tick(.01f);
    CHECK(expire.projectiles[0].target == 0);
    expire.players.at(1).input.fire = false;
    expire.players.at(2).position = {0, 0, -10};
    advance(expire, 5.1f);
    CHECK(expire.projectiles.empty());
}
void returnClearsProjectiles()
{
    auto s = duel(1, 5);
    s.Tick(.01f);
    CHECK(s.projectiles.size() == 1);
    CHECK(!s.Action(2, "return", ""));
    CHECK(s.projectiles.size() == 1);
    CHECK(s.Action(1, "return", ""));
    CHECK(s.phase == Phase::Lobby && s.projectiles.empty());
    Simulation client;
    CHECK(client.Restore(s.Snapshot()));
    CHECK(client.projectiles.empty());
    advance(s, 1);
    CHECK(s.projectiles.empty());
    CHECK(s.Action(2, "ready", "1"));
    CHECK(s.Action(1, "start", ""));
    advance(s, 40.1f);
    CHECK(s.phase == Phase::Fight && s.projectiles.empty());
    for (auto &[id, p] : s.players)
        CHECK(p.health == 100 && p.blind == 0);
}
void snapshots()
{
    Simulation s;
    for (unsigned id = 1; id <= 32; ++id)
        CHECK(s.Add(id, "A"));
    for (unsigned id = 2; id <= 32; ++id)
        s.Action(id, "ready", "1");
    s.Action(1, "start", "");
    advance(s, 41);
    s.players.at(1).health = 73.25f;
    s.players.at(1).knockback = {1, 2, 3};
    s.players.at(1).blind = 1.5f;
    s.blocks.resize(512);
    for (size_t i = 0; i < s.blocks.size(); ++i)
    {
        auto &b = s.blocks[i];
        b.owner = 1;
        b.kind = i % 7;
        b.x = 100;
        b.y = 8;
        b.z = -102;
        b.rotation = 90;
        b.pickupAvailable = false;
    }
    Projectile missile;
    missile.owner = 1;
    missile.target = 2;
    missile.direction = {0, 0, -1};
    s.projectiles = {missile};
    auto encoded = s.Snapshot();
    CHECK(encoded.size() > 1100 && encoded.size() <= 65536);
    Simulation copy;
    copy.worldMove = [](Vec3, Vec3 q) { return q; };
    CHECK(copy.Restore(encoded));
    CHECK(copy.players.size() == 32 && copy.blocks.size() == 512 && copy.projectiles.size() == 1);
    CHECK(copy.players.at(1).health == 73.25f && copy.players.at(1).blind == 1.5f &&
          copy.players.at(1).knockback.z == 3);
    CHECK(copy.blocks[0].y == 8 && copy.blocks[0].rotation == 90 && !copy.blocks[0].pickupAvailable);
    CHECK(copy.worldMove != nullptr);
    CHECK(copy.Snapshot() == encoded);
    auto before = copy.Snapshot();
    CHECK(!copy.Restore(encoded + " junk"));
    CHECK(copy.Snapshot() == before);
    CHECK(!copy.Restore(std::string(65537, 'x')));
    CHECK(!copy.Restore("2 99"));
    for (unsigned id = 1; id <= 32; ++id)
        CHECK(!copy.Action(id, "input", "nan 0 0 0 0 0 0"));
    CHECK(!copy.Action(0, "return", ""));
}
void configurationSnapshots()
{
    // Exhaust every public lives/builds combination, including values above defaults.
    for (int lives = 1; lives <= 10; ++lives)
        for (int builds = 1; builds <= 10; ++builds)
        {
            Simulation host, client;
            host.config.lives = lives;
            host.config.builds = builds;
            CHECK(host.Add(1, "Host"));
            CHECK(host.Add(2, "Guest"));
            CHECK(host.Action(2, "ready", "1"));
            CHECK(host.Action(1, "start", ""));
            client.config.lives = 2;
            client.config.builds = 2;
            client.worldRay = [](Vec3, Vec3, float range) { return range; };
            client.worldMove = [](Vec3, Vec3 q) { return q; };
            for (Phase phase : {Phase::Build, Phase::Fight, Phase::Lobby})
            {
                if (phase == Phase::Fight)
                    advance(host, 40.1f);
                if (phase == Phase::Lobby)
                    CHECK(host.Action(1, "return", ""));
                CHECK(host.phase == phase);
                CHECK(host.players.at(1).lives == lives && host.players.at(1).builds == builds);
                auto encoded = host.Snapshot();
                CHECK(client.Restore(encoded));
                CHECK(client.Snapshot() == encoded);
                CHECK(client.config.lives == 2 && client.config.builds == 2 && client.worldRay &&
                      client.worldMove);
            }
        }
}
void cumulativeStatsSnapshots()
{
    for (int value : {101, 1001, std::numeric_limits<int>::max() - 1, std::numeric_limits<int>::max()})
    {
        Simulation host, client;
        CHECK(host.Add(1, "Host"));
        auto &p = host.players.at(1);
        p.kills = p.deaths = p.points = value;
        CHECK(host.Action(1, "start", ""));
        CHECK(host.Action(1, "return", ""));
        CHECK(p.kills == value && p.deaths == value && p.points == value);
        auto encoded = host.Snapshot();
        CHECK(client.Restore(encoded));
        CHECK(client.Snapshot() == encoded);
        for (int field = 0; field < 3; ++field)
        {
            auto bad = host;
            auto &b = bad.players.at(1);
            (field == 0 ? b.kills : field == 1 ? b.deaths : b.points) = -1;
            CHECK(!client.Restore(bad.Snapshot()));
            CHECK(client.Snapshot() == encoded);
        }
    }
}
void saturatingStats()
{
    const int maximum = std::numeric_limits<int>::max();
    for (int initial : {0, maximum - 6, maximum - 3, maximum - 1, maximum})
    {
        auto expected = [&](int increment) {
            return initial > maximum - increment ? maximum : initial + increment;
        };
        for (int cause = 0; cause < 3; ++cause)
        {
            auto s = duel(0);
            auto &a = s.players.at(1);
            auto &t = s.players.at(2);
            a.kills = a.points = t.deaths = t.points = initial;
            if (cause == 0)
                t.health = 1; // Real lethal rifle damage.
            if (cause == 1)
            {
                a.input.fire = false;
                t.position.y = -11;
            }
            if (cause == 2)
            {
                a.input.fire = false;
                t.health = 1;
                t.surface = Detail::Surface::Spikey;
            }
            s.Tick(1.f / 60.f);
            CHECK(t.health == 0);
            CHECK(t.deaths == expected(1) && t.points == expected(3));
            CHECK(a.kills == (cause == 0 ? expected(1) : initial));
            CHECK(a.points == (cause == 0 ? expected(6) : initial));
            Simulation copy;
            CHECK(copy.Restore(s.Snapshot()));
            CHECK(copy.Snapshot() == s.Snapshot());
        }
    }
}
void ConstructionToolEvents()
{
    Canis::App app;
    auto entity = app.scene.CreateEntity("Construction tool");
    ConstructionTool tool(entity);
    tool.noticeSeconds = .1f;

    Simulation match;
    CHECK(match.Add(1, "Host"));
    CHECK(match.Action(1, "start", ""));
    auto &player = match.players.at(1);

    int placements = 0;
    int scroll = 0;
    int rotation = 0;
    tool.placementRequested.Connect([&] { ++placements; });
    tool.scrollRequested.Connect([&](int _value) { scroll += _value; });
    tool.rotationRequested.Connect([&](int _value) { rotation = _value; });

    PlayerInput input;
    input.selection = 1;
    input.rotation = -1;
    input.place = true;
    player.builds = 0;
    tool.ReadInput(input, match, player, {0, -.5f});
    CHECK(scroll == 1 && rotation == -1 && placements == 0);
    CHECK(tool.Notice() == "No placements left this round");
    tool.Update(.1f);
    CHECK(tool.Notice().empty());

    player.builds = 1;
    player.position = {0, 0, 0};
    input.selection = input.rotation = 0;
    tool.ReadInput(input, match, player, {0, -.5f});
    CHECK(scroll == 1 && rotation == 0 && placements == 1);
    CHECK(match.blocks.empty() && player.builds == 1);

    player.input.pitch = -.5f;
    CHECK(match.Action(1, "place", ""));
    CHECK(match.blocks.size() == 1 && player.builds == 0);
}

void NetworkPickupPrefab()
{
    using namespace Canis;

    App app;
    Editor editor;
    app.scene.app = &app;
    app.RegisterDefaults(editor);
    RegisterHealthPickupScript(app);
    NetworkPrefabSet pickups;

    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    const NetworkPrefabSpawn spawn{
        .id = 17,
        .prefab = {.path = (root / "project/assets/Prefabs/HealthPickup.scene").string()},
        .position = {2, 4, 6}
    };

    pickups.Begin(3);
    auto first = pickups.Spawn(app.scene, spawn, NetworkReplicaRole::Guest, 2);
    CHECK(first && pickups.Spawn(app.scene, spawn, NetworkReplicaRole::Guest, 2) == first);
    CHECK(first.GetComponent<NetworkIdentity>().netId == 17);
    CHECK(!first.GetComponent<NetworkIdentity>().localOwned);
    CHECK(!first.GetComponent<NetworkIdentity>().replicateTransform);
    auto *pickup = first.GetScript<HealthPickup>();
    CHECK(pickup && pickup->available.Value());
    pickup->Update(.2f);
    CHECK(first.GetComponent<Transform>().position.y > spawn.position.y);

    int collected = 0;
    pickup->collected.Connect([&] { ++collected; });
    pickup->ApplyAvailability(false);
    pickup->ApplyAvailability(false);
    CHECK(collected == 1 && !pickup->available.Value());
    CHECK(pickups.Despawn(17) && !first && !pickups.Find(17));

    pickups.Begin(4);
    auto second = pickups.Spawn(app.scene, spawn, NetworkReplicaRole::Authority, 1);
    CHECK(second && second.GetComponent<NetworkIdentity>().localOwned);
    pickups.Begin(4);
    CHECK(pickups.Find(17) == second);
    pickups.Begin(5);
    CHECK(!second && !pickups.Find(17));
}

void snapshotValidation()
{
    Simulation s;
    s.Add(1, "Quoted \\\"Name\\\"");
    s.Action(1, "start", "");
    auto &p = s.players.at(1);
    p.primary = p.selected = 3;
    p.weapon = {2, .123456789f, 1.25f};
    p.ammoBank[4] = 2;
    p.input = {.75f, -.5f, 1.23456789f, -.25f, true, true, true};
    p.position = {-51, 8, -102};
    p.velocity = 6.125f;
    p.grounded = false;
    p.surface = Detail::Surface::Sticky;
    p.slippery = {.123456789f, 0, .987654321f};
    p.rotateDirection = -1;
    p.placementRotation = -35.5f;
    p.building = 6;
    p.spawnLane = 1;
    p.respawn = 2.5f;
    Block b;
    b.owner = 1;
    b.kind = 6;
    b.normal = {.6f, .8f, 0};
    s.blocks = {b};
    Projectile missile;
    missile.owner = 1;
    missile.direction = {0, 0, -1};
    s.projectiles.resize(256, missile);
    Simulation copy;
    copy.ConfigureMap("Farm");
    copy.config.buildSeconds = 12;
    copy.movement.walk = 7;
    copy.worldRay = [](Vec3, Vec3, float range) { return range; };
    copy.worldMove = [](Vec3, Vec3 q) { return q; };
    auto encoded = s.Snapshot();
    CHECK(copy.Restore(encoded));
    CHECK(copy.Snapshot() == encoded);
    CHECK(copy.players.at(1).weapon.cooldown == p.weapon.cooldown);
    CHECK(copy.players.at(1).input.jump && copy.players.at(1).ammoBank[4] == 2);
    CHECK(copy.players.at(1).slippery.x == p.slippery.x && copy.projectiles.size() == 256);
    CHECK(copy.mapName == "Farm" && copy.spawns[0][0].y == 8 && copy.config.buildSeconds == 12);
    CHECK(copy.movement.walk == 7 && copy.worldRay && copy.worldMove);
    auto reject = [&](const Simulation &bad) {
        CHECK(!copy.Restore(bad.Snapshot()));
        CHECK(copy.Snapshot() == encoded);
    };
    auto bad = s;
    bad.players.at(1).lives = 11;
    reject(bad);
    bad = s;
    bad.players.at(1).builds = 11;
    reject(bad);
    bad = s;
    bad.players.at(1).lives = -1;
    reject(bad);
    bad = s;
    bad.players.at(1).builds = -1;
    reject(bad);
    bad = s;
    bad.players.at(1).selected = 6;
    reject(bad);
    bad = s;
    bad.players.at(1).weapon.ammo = 4;
    reject(bad);
    bad = s;
    bad.players.at(1).ammoBank[4] = 7;
    reject(bad);
    bad = s;
    bad.players.at(1).health = 101;
    reject(bad);
    bad = s;
    bad.players.at(1).health = std::numeric_limits<float>::quiet_NaN();
    reject(bad);
    bad = s;
    bad.players.at(1).position.x = std::numeric_limits<float>::infinity();
    reject(bad);
    bad = s;
    bad.players.at(1).input.forward = 1.1f;
    reject(bad);
    bad = s;
    bad.players.at(1).name = "Bad|Name";
    reject(bad);
    bad = s;
    bad.blocks[0].kind = 7;
    reject(bad);
    bad = s;
    bad.projectiles[0].lifetime = 6;
    reject(bad);
    bad = s;
    bad.projectiles.resize(257, missile);
    reject(bad);
    bad = s;
    bad.projectiles.clear();
    bad.blocks.resize(513, b);
    reject(bad);
    bad = s;
    bad.projectiles.clear();
    for (unsigned id = 2; id <= 33; ++id)
    {
        auto player = p;
        player.id = id;
        bad.players.emplace(id, player);
    }
    reject(bad);
    // Every truncated prefix must fail transactionally, not apply partial state.
    for (size_t cut = 0; cut < encoded.size() - 1; ++cut)
    {
        CHECK(!copy.Restore(encoded.substr(0, cut)));
        CHECK(copy.Snapshot() == encoded);
    }
    CHECK(!copy.Restore("1 0 1 0 0 -1 0 0 0"));
    CHECK(copy.Snapshot() == encoded);
    auto full = s;
    for (unsigned id = 2; id <= 32; ++id)
    {
        auto player = p;
        player.id = id;
        full.players.emplace(id, player);
    }
    full.blocks.resize(512, b);
    auto maximum = full.Snapshot();
    CHECK(!maximum.empty() && maximum.size() <= 65536);
    CHECK(copy.Restore(maximum));
    CHECK(copy.players.size() == 32 && copy.blocks.size() == 512 && copy.projectiles.size() == 256);
    CHECK(copy.Snapshot() == maximum);
}
int main()
{
    try
    {
#define RUN(test)                                                                                            \
    do                                                                                                       \
    {                                                                                                        \
        test();                                                                                              \
        std::cout << "PASS " #test "\n";                                                                     \
    } while (0)
        RUN(registry);
        RUN(rounds);
        RUN(ReplayTiedRound);
        RUN(PrimaryWeaponPool);
        RUN(inventory);
        RUN(geometryMovement);
        RUN(upwardStep);
        RUN(MapRotation);
        RUN(construction);
        RUN(ConstructionToolEvents);
        RUN(NetworkPickupPrefab);
        RUN(surfaces);
        RUN(combat);
        RUN(sharks);
        RUN(returnClearsProjectiles);
        RUN(snapshots);
        RUN(configurationSnapshots);
        RUN(cumulativeStatsSnapshots);
        RUN(saturatingStats);
        RUN(snapshotValidation);
#undef RUN
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
