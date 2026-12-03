#include <Canis/App.hpp>
#include <RigTheMap/NetworkGame.hpp>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>
int main(int argc, char **argv)
{
    if (argc != 7)
        return 2;
    bool relay = std::string(argv[1]) == "relay", host = std::string(argv[2]) == "host";
    int port = std::atoi(argv[3]);
    Canis::App app;
    auto &net = app.GetNetwork();
    RigTheMap::NetworkGame game(net);
    // Explicit authoritative test arena, independent of changing imported map spawns.
    game.state.spawns = {{{{0, 0, 6}}, {{0, 0, -6}}}};
    game.state.config.lives = 1;
    game.state.config.buildSeconds = 1;
    constexpr auto scene = "assets/RigTheMap/native_arena.scene";
    bool ok =
        host ? (relay ? net.HostRelay("127.0.0.1", port, "Host", scene, 4) : net.Host(port, "Host", scene))
             : (relay ? net.JoinRelay("127.0.0.1", std::atoi(argv[4]), port, "Guest", scene)
                      : net.Join("127.0.0.1", port, "Guest", scene));
    if (!ok)
    {
        std::cerr << "Network startup failed: " << net.GetLastNetworkError() << '\n';
        return 3;
    }
    bool wrote = false, placed = false, moved = false, jumped = false, reloaded = false, damaged = false,
         malice = false, placeSent = false, readySent = false, startSent = false;
    bool finished = false;
    float elapsed = 0, phaseAge = 0, end = 0, reloadHold = 0;
    int last = -1, reloadStage = 0, lastRound = 0;
    while (elapsed < 28)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
        constexpr float dt = 1.f / 60;
        elapsed += dt;
        net.Update(dt);
        game.Update(dt);
        if (finished)
        {
            end += dt;
            if (end > 2.f)
                return 0;
            continue;
        }
        if (host && !wrote && net.GetLocalClientId() && (!relay || net.GetLobbyCode()))
        {
            std::ofstream(argv[5]) << (relay ? net.GetLobbyCode() : 1);
            wrote = true;
        }
        auto &s = game.state;
        if (!net.GetLocalClientId() || !s.players.count(1) || !s.players.count(2))
            continue;
        if (int(s.phase) != last || s.round != lastRound)
        {
            last = int(s.phase);
            lastRound = s.round;
            phaseAge = 0;
        }
        phaseAge += dt;
        auto &a = s.players.at(1);
        auto &b = s.players.at(2);
        placed |= !s.blocks.empty();
        moved |= std::abs(b.position.x) > .05f;
        jumped |= b.position.y > .1f;
        damaged |= b.health > 0 && b.health < 100;
        if (s.phase == RigTheMap::Phase::Lobby)
        {
            if (!readySent)
            {
                game.Send("ready", "1");
                readySent = true;
            }
            if (host && b.ready && !startSent)
            {
                game.Send("start");
                startSent = true;
            }
        }
        if (s.phase == RigTheMap::Phase::Build)
        {
            if (!placeSent)
            {
                game.Send("place", host ? "2 8 0" : "2 -8 0");
                placeSent = true;
            }
            if (!host)
                game.Send("input", phaseAge < .25f ? "0 1 3.14159 0 0 1 0" : "0 0 3.14159 0 0 0 0");
        }
        if (!host && !malice && s.phase == RigTheMap::Phase::Build)
        {
            game.Send("health", "999"); // client cannot author health
            game.Send("start");         // host-only action
            game.Send("place", "2 99999 0");
            game.Send("input", "nan 0 0 0 1 0 0");
            net.SendGameAction("rtm", "1 return "); // obsolete/replayed protocol
            net.SendGameAction("rtm2", "2 R 18446744073709551615 return -");
            net.SendGameAction("rtm2", "2 R -1 return -");
            net.SendGameAction("rtm2", "2 R 1 return zz");
            malice = true;
        }
        if (s.phase == RigTheMap::Phase::Fight && host)
        {
            // Fixed secondary is available for all randomized primaries. Aim at the
            // actual moving authoritative target, never edit health or force victory.
            if (a.selected != 4)
            {
                game.Send("weapon", "4");
                continue;
            }
            float dx = b.position.x - a.position.x, dz = b.position.z - a.position.z;
            float yaw = std::atan2(dx, -dz),
                  pitch = std::atan2(b.position.y - a.position.y - .3f, std::hypot(dx, dz));
            auto input = [&](bool fire, bool miss = false) {
                std::ostringstream p;
                p << "0 0 " << (miss ? 1.5f : yaw) << ' ' << pitch << ' ' << int(fire) << " 0 0";
                game.Send("input", p.str());
            };
            if (s.round == 1 && reloadStage == 0)
            {
                input(true, true);
                if (a.weapon.ammo < 6)
                {
                    input(false);
                    game.Send("reload");
                    reloadStage = 1;
                }
            }
            else if (s.round == 1 && reloadStage == 1)
            {
                input(false);
                if (a.weapon.ammo == 6 && a.weapon.reload == 0)
                {
                    reloadStage = 2;
                    reloaded = true;
                }
            }
            else if (s.round == 1 && reloadStage == 2 && reloadHold < .35f)
            {
                // Keep the completed reload observable across snapshot intervals
                // (and the injected dropped chunk), before firing the next shot.
                reloadHold += dt;
                input(false);
            }
            else
                input(true);
        }
        if (!host && a.weapon.reload > 0)
            reloadStage = 1;
        if (!host && reloadStage == 1 && a.selected == 4 && a.weapon.ammo == 6 && a.weapon.reload == 0)
            reloaded = true;
        if (s.phase == RigTheMap::Phase::Over)
        {
            end += dt;
            // Capture while both players exist, then keep pumping transport
            // independently of roster membership so BYE cannot skip finalization.
            if (end > .25f)
            {
                std::ofstream o(argv[6]);
                o << "{\"local_id\":" << net.GetLocalClientId() << ",\"phase\":" << int(s.phase)
                  << ",\"wins\":" << s.wins[0] << ",\"kills\":" << a.kills << ",\"deaths\":" << b.deaths
                  << ",\"placed\":" << placed << ",\"blocks\":" << s.blocks.size() << ",\"moved\":" << moved
                  << ",\"jumped\":" << jumped << ",\"damaged\":" << damaged << ",\"reloaded\":" << reloaded
                  << ",\"rejected\":" << game.rejected << ",\"delivery_failures\":" << game.deliveryFailures
                  << "}\n";
                std::cout << s.Snapshot() << '\n';
                finished = true;
            }
        }
    }
    std::cerr << "Timed out: id=" << net.GetLocalClientId() << ' ' << net.GetStatusText() << ' '
              << game.state.Snapshot() << '\n';
    return 4;
}
