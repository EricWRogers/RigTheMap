#include <CombatEvent.hpp>
#include <Simulation.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#define CHECK(c)                                                                                             \
    do                                                                                                       \
    {                                                                                                        \
        if (!(c))                                                                                            \
            throw std::runtime_error(#c);                                                                    \
    } while (0)
void advance(Simulation &s, float t)
{
    while (t > .00001f)
    {
        float d = std::min(t, .01f);
        s.Tick(d);
        t -= d;
    }
}
Simulation fight(int weapon)
{
    Simulation s;
    s.config.buildSeconds = .01f;
    s.Add(1, "Shooter");
    s.Add(2, "Target");
    s.Action(2, "ready", "1");
    s.Action(1, "start", "");
    s.Tick(.02f);
    auto &p = s.players.at(1);
    p.position = {0, 0, 0};
    p.primary = weapon;
    p.selected = weapon;
    p.weapon.ammo = weapons[weapon].magazine;
    p.weapon.cooldown = p.weapon.reload = 0;
    s.players.at(2).position = {0, 0, -50};
    s.worldRay = [](Vec3, Vec3, float maximum) { return std::min(20.f, maximum); };
    s.worldNormal = [](Vec3, Vec3, float) { return Vec3{0, 0, 1}; };
    return s;
}
void fire(Simulation &s)
{
    CHECK(s.Action(1, "input", "0 0 0 0 1 0 0"));
    s.Tick(.01f);
    CHECK(s.Action(1, "input", "0 0 0 0 0 0 0"));
}

void checkLateRoundSnapshot()
{
    Simulation host;
    host.config.buildSeconds = .01f;
    host.config.lives = 1;
    for (std::uint32_t id = 1; id <= 4; ++id)
    {
        CHECK(host.Add(id, "Player"));
        CHECK(host.Action(id, "ready", "1"));
    }
    CHECK(host.Action(1, "start", ""));
    host.Tick(.02f);
    CHECK(host.phase == Phase::Fight);
    host.config.buildSeconds = 10;

    for (auto &[id, player] : host.players)
    {
        player.position = {10.125f * id, 0, 0};
        player.selected = player.primary = 3;
        CHECK(host.Action(id, "input", "0 0 0 0 1 0 0"));
    }
    for (int volley = 0; volley < 4; ++volley)
    {
        for (auto &[id, player] : host.players)
            player.weapon = {weapons[3].magazine, 0, 0};
        host.Tick(.01f);
    }
    CHECK(host.combatEvents.size() == maxCombatEvents);
    Simulation guest;
    CHECK(guest.Restore(host.NetworkSnapshot()));
    CHECK(!guest.combatEvents.empty() && guest.combatEvents.size() < maxCombatEvents);
    CHECK(guest.combatEvents.back().serial == host.LastCombatSerial());
    auto withoutEffects = host;
    withoutEffects.combatEvents.clear();
    CHECK(host.NetworkSnapshot().size() <= withoutEffects.Snapshot().size() + 4097);

    for (auto &[id, player] : host.players)
    {
        CHECK(host.Action(id, "input", "0 0 0 0 0 0 0"));
        if (player.team == 1)
            player.health = player.lives = 0;
    }
    host.Tick(.01f);
    CHECK(host.phase == Phase::Build && host.round == 2);
    host.blocks.resize(36);
    advance(host, .25f);
    const auto before = host.Snapshot().size();
    const auto network = host.NetworkSnapshot();
    CHECK(guest.Restore(network));
    CHECK(guest.round == 2 && guest.phase == Phase::Build && guest.players.size() == 4);
    CHECK(guest.blocks.size() == 36 && guest.combatEvents.empty());
    CHECK(guest.LastCombatSerial() == host.LastCombatSerial());
    CHECK(network.size() * 3 < before);
    std::cout << "Four-player second build snapshot: " << before << " bytes with combat history, "
              << network.size() << " bytes on the network\n";
}

int main()
{
    try
    {
        checkLateRoundSnapshot();
        {
            auto match = fight(0);
            match.worldRay = {};
            auto &target = match.players.at(2);
            target.position = {50, 0, -50};
            fire(match);
            const auto &event = match.combatEvents.back();
            CHECK(event.hit == CombatHit::Miss && event.normal == Vec3(0));
            Simulation remote;
            CHECK(remote.Restore(match.Snapshot()));
        }
        {
            auto s = fight(0);
            fire(s);
            CHECK(s.combatEvents.size() == 1);
            auto &e = s.combatEvents.back();
            CHECK(e.weapon == 0 && e.shooter == 1 && e.serial > 0);
            CHECK(e.hit == CombatHit::World);
            CHECK(std::abs(e.point.z + 20) < .001f);
            CHECK(e.normal.z == 1);
            CHECK(s.players.at(2).health == 100);
        }
        {
            auto s = fight(0);
            s.players.at(2).position = {0, 0, -5};
            fire(s);
            CHECK(s.players.at(2).health == 85);
            auto &e = s.combatEvents.back();
            CHECK(e.hit == CombatHit::Player && e.target == 2);
            CHECK(e.point.z > -5);
        }
        {
            auto s = fight(pistolWeapon);
            auto &player = s.players.at(1);
            const auto &rules = s.weaponRules[pistolWeapon];
            player.weapon.ammo = 2;
            fire(s);
            CHECK(player.weapon.ammo == 1 && player.weapon.reload == 0);
            advance(s, rules.interval);
            fire(s);
            CHECK(player.weapon.ammo == 0 && player.weapon.reload == rules.reload);
            CHECK(s.combatEvents.size() == 2);

            Simulation remote;
            CHECK(remote.Restore(s.NetworkSnapshot()));
            CHECK(remote.players.at(1).weapon.ammo == 0);
            CHECK(remote.players.at(1).weapon.reload == rules.reload);

            advance(s, rules.interval);
            fire(s);
            CHECK(s.combatEvents.size() == 2);
            CHECK(player.weapon.ammo == 0 && player.weapon.reload > 0);
            advance(s, rules.reload);
            CHECK(player.weapon.ammo == rules.magazine && player.weapon.reload == 0);
        }
        {
            auto s = fight(pistolWeapon);
            s.weaponRules[pistolWeapon].reload = 0;
            auto &player = s.players.at(1);
            player.weapon.ammo = 1;
            fire(s);
            CHECK(s.combatEvents.size() == 1);
            CHECK(player.weapon.ammo == s.weaponRules[pistolWeapon].magazine);
            CHECK(player.weapon.reload == 0);
        }
        {
            auto s = fight(3);
            fire(s);
            CHECK(s.combatEvents.size() == 7);
            CHECK(std::ranges::count(s.combatEvents, true, &CombatEvent::startsShot) == 1);
            Simulation remote;
            CHECK(remote.Restore(s.Snapshot()));
            CHECK(std::ranges::count(remote.combatEvents, true, &CombatEvent::startsShot) == 1);
            CHECK(s.players.at(1).weapon.ammo == 2);
            CHECK(s.combatEvents.front().direction.x != s.combatEvents.back().direction.x);
        }
        {
            auto s = fight(2);
            s.players.at(2).position = {0, 0, -1.5f};
            fire(s);
            CHECK(s.players.at(2).health == 100);
            CHECK(s.players.at(1).hammerWindup > 0);
            CHECK(s.combatEvents.back().kind == CombatEventKind::HammerSwing);
            advance(s, .20f);
            CHECK(s.players.at(2).health == 100);
            advance(s, .03f);
            CHECK(s.players.at(2).health == 65);
            CHECK(s.combatEvents.back().kind == CombatEventKind::HammerImpact);
            advance(s, .2f);
            CHECK(s.players.at(2).health == 65);
        }
        {
            auto s = fight(2);
            s.players.at(2).position = {0, 0, -1.5f};
            fire(s);
            CHECK(s.Action(1, "slot", "1"));
            advance(s, .3f);
            CHECK(s.players.at(2).health == 100);
            CHECK(s.players.at(1).hammerWindup == 0);
        }
        {
            auto s = fight(0);
            for (int n = 0; n < 150; ++n)
            {
                auto &p = s.players.at(1);
                p.weapon.ammo = 30;
                p.weapon.cooldown = 0;
                fire(s);
            }
            CHECK(s.combatEvents.size() == maxCombatEvents);
            auto encoded = s.Snapshot();
            Simulation copy;
            CHECK(copy.Restore(encoded));
            CHECK(copy.combatEvents.size() == maxCombatEvents);
            CHECK(copy.combatEvents.back().serial == s.combatEvents.back().serial);
            auto old = copy.Snapshot();
            CHECK(!copy.Restore(encoded + " bad"));
            CHECK(copy.Snapshot() == old);
            CHECK(s.Action(1, "return", ""));
            CHECK(s.combatEvents.empty());
        }
        {
            auto s = fight(2);
            s.players.at(2).position = {0, 0, -1.5f};
            fire(s);
            auto copy = s;
            CHECK(copy.Restore(s.Snapshot()));
            CHECK(copy.players.at(1).hammerWindup == s.players.at(1).hammerWindup);
            advance(copy, .23f);
            CHECK(copy.players.at(2).health == 65);
            CHECK(copy.combatEvents.size() == 2);
            CHECK(copy.combatEvents.back().serial > copy.combatEvents.front().serial);
        }
        {
            auto s = fight(0);
            fire(s);
            auto encoded = s.Snapshot();
            auto copy = s;
            auto reject = [&](Simulation bad) {
                CHECK(!copy.Restore(bad.Snapshot()));
                CHECK(copy.Snapshot() == encoded);
            };
            auto bad = s;
            bad.combatEvents.back().direction = {};
            reject(bad);
            bad = s;
            bad.combatEvents.back().serial = 0;
            reject(bad);
            bad = s;
            bad.combatEvents.back().weapon = 1;
            reject(bad);
            bad = s;
            bad.combatEvents.back().normal = {};
            reject(bad);
            bad = s;
            bad.combatEvents.back().point.x = std::numeric_limits<float>::quiet_NaN();
            reject(bad);
            bad = s;
            bad.combatEvents.back().hit = CombatHit::Player;
            bad.combatEvents.back().target = 0;
            reject(bad);
            CHECK(!s.Action(1, "impact", "2 100"));
            CHECK(s.players.at(2).health == 100);
        }
        {
            auto s = fight(0);
            s.players.at(2).position = {0, 0, -5};
            s.players.at(2).health = 1;
            s.players.at(2).lives = 1;
            fire(s);
            CHECK(s.phase == Phase::Build);
            CHECK(!s.combatEvents.empty());
            CHECK(s.combatEvents.back().hit == CombatHit::Player);
            auto copy = s;
            CHECK(copy.Restore(s.Snapshot()));
        }
        {
            auto s = fight(2);
            s.players.at(2).position = {0, 0, -1.5f};
            fire(s);
            s.players.at(1).health = 20;
            auto &enemy = s.players.at(2);
            enemy.primary = enemy.selected = 4;
            enemy.weapon = {weapons[4].magazine, 0, 0};
            CHECK(s.Action(2, "input", "0 0 3.14159265 0 1 0 0"));
            s.Tick(.01f);
            CHECK(s.players.at(1).health == 0);
            CHECK(s.players.at(1).hammerWindup == 0);
            CHECK(s.Action(2, "input", "0 0 3.14159265 0 0 0 0"));
            advance(s, .35f);
            CHECK(enemy.health == 100);
            for (const auto &e : s.combatEvents)
                CHECK(e.kind != CombatEventKind::HammerImpact);
        }
        {
            auto s = fight(2);
            fire(s);
            CHECK(s.Action(1, "return", ""));
            CHECK(s.players.at(1).hammerWindup == 0);
            advance(s, .3f);
            CHECK(s.Action(1, "start", ""));
            advance(s, .03f);
            CHECK(s.phase == Phase::Fight);
            CHECK(s.players.at(2).health == 100);
            for (const auto &e : s.combatEvents)
                CHECK(e.kind != CombatEventKind::HammerImpact);
        }
        {
            auto s = fight(2);
            fire(s);
            s.players.at(2).lives = 0;
            s.Tick(.01f);
            CHECK(s.phase == Phase::Build);
            CHECK(s.players.at(1).hammerWindup == 0);
            advance(s, .3f);
            CHECK(s.phase == Phase::Fight);
            CHECK(s.players.at(2).health == 100);
            for (const auto &e : s.combatEvents)
                CHECK(e.kind != CombatEventKind::HammerImpact);
        }
        std::cout << "PASS authoritative shot/pellet events, bounded transactional replication, hammer "
                     "delayed impact and switch/death/phase cancellation\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
