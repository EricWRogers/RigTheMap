#include <RigTheMap/CombatEvent.hpp>
#include <RigTheMap/Simulation.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace RigTheMap;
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
int main()
{
    try
    {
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
