#include <Canis/App.hpp>
#include <Construction/ConstructionRequests.hpp>
#include <Multiplayer/NetworkGame.hpp>
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>
namespace
{
std::uint64_t Revision(Canis::NetworkSession &_net, const char *_key)
{
    std::string chunk, version;
    std::uint64_t revision = 0;
    assert(_net.TryGetGameState(_key, chunk));
    std::istringstream packet(chunk);
    assert(packet >> version >> revision);
    return revision;
}

std::string PublishedSnapshot(Canis::NetworkSession &_net)
{
    Wire::Assembly assembly;
    std::uint64_t revision = 0;
    std::string chunk, snapshot;
    for (std::size_t i = 0; i < Wire::maxChunks && _net.TryGetGameState("rtm_chunk_" + std::to_string(i), chunk);
         ++i)
        if (assembly.Accept(chunk, revision, snapshot))
            return snapshot;
    assert(false);
    return {};
}

void CheckInterpolation()
{
    Simulation state;
    assert(state.Add(1, "Host"));
    auto &player = state.players.at(1);
    PlayerMotion motion;

    player.position = {0, 0, 0};
    player.input.yaw = Canis::TAU - .1f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 10));
    player.position.x = .1f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 12));
    player.position.x = .2f;
    player.input.yaw = .1f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 14));

    motion.Advance(4.f / PlayerMotion::tickRate);
    auto remote = motion.Sample(player, state.phase, state.round);
    assert(Canis::Abs(remote.position.x - .15f) < .001f);
    assert(Canis::Abs(Canis::Remainder(remote.input.yaw, Canis::TAU)) < .001f);

    player.position = {20, 0, 0};
    ++player.deaths;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 16));
    assert(motion.Sample(player, state.phase, state.round).position == player.position);

    state.phase = Phase::Build;
    player.position = {0, 0, -20};
    assert(motion.Restore(PlayerMotion::Snapshot(state), 18));
    assert(motion.Sample(player, state.phase, state.round).position == player.position);
}

void CheckLocalPrediction()
{
    using namespace Canis;
    constexpr float step = 1.f / PlayerMotion::tickRate;
    Simulation state;
    assert(state.Add(1, "Host") && state.Add(2, "Guest"));
    state.phase = Phase::Fight;
    auto &guest = state.players.at(2);
    guest.position = {0, 0, 0};
    guest.input = {};
    LocalPrediction prediction;
    prediction.Confirm(state, guest, 0);

    Detail::MoveIntent move;
    move.strafe = 1.f;
    prediction.Step(state, 1, move, step);
    prediction.Step(state, 2, move, step);
    assert(guest.position.x == 0);
    guest.input = move;
    state.Tick(step);
    assert(Abs(guest.position.x - state.movement.walk * step) < .0001f);
    prediction.Confirm(state, guest, 1);
    auto predicted = prediction.View(state, {}, 0);
    assert(predicted && Abs(predicted->x - 2 * state.movement.walk * step) < .0001f);

    guest.position = {3, 0, 0};
    prediction.Confirm(state, guest, 2);
    assert(prediction.View(state, {}, 0) == guest.position);

    state.worldMove = [](Vec3 _old, Vec3 _proposed) {
        return Vec3{Min(_old.x, _proposed.x), _old.y, _proposed.z};
    };
    prediction.Step(state, 3, move, step);
    assert(prediction.View(state, move, step) == guest.position);

    guest.health = 0;
    ++guest.deaths;
    prediction.Confirm(state, guest, 3);
    assert(!prediction.View(state, move, step));
}

void CheckRoundTwoCamera()
{
    using namespace Canis;
    using namespace std::chrono_literals;
    constexpr float step = 1.f / PlayerMotion::tickRate;
    constexpr auto scene = "assets/native_arena.scene";
    App app;
    auto &transport = app.GetNetwork();
    NetworkGame host(transport);
    const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
    auto port = static_cast<std::uint16_t>(40000 + seed % 20000);
    for (int attempt = 0; attempt < 16 && !transport.Host(port, "Host", scene); ++attempt)
        ++port;
    assert(transport.IsHost());

    std::array<NetworkSession, 3> peers{NetworkSession(app), NetworkSession(app), NetworkSession(app)};
    std::array<NetworkGame, 3> guests{NetworkGame(peers[0]), NetworkGame(peers[1]), NetworkGame(peers[2])};
    for (auto &peer : peers)
        assert(peer.Join("127.0.0.1", port, "Guest", scene));

    bool updateLastGuest = true;
    auto pumpGuests = [&] {
        std::this_thread::sleep_for(1ms);
        for (auto &guest : guests)
        {
            guest.net.Update(step);
            if (updateLastGuest || &guest != &guests.back())
                guest.Update(step);
        }
    };
    auto pump = [&] {
        transport.Update(step);
        host.Update(step);
        pumpGuests();
    };
    auto waitFor = [&](auto _condition) {
        for (int attempts = 0; attempts < 1000 && !_condition(); ++attempts)
            pump();
        assert(_condition());
    };

    waitFor([&] {
        return std::ranges::all_of(guests, [](const auto &_guest) { return _guest.state.players.size() == 4; });
    });
    assert(host.state.players.size() == 4);
    for (const auto &guest : guests)
        assert(host.state.Action(guest.net.GetLocalClientId(), "ready", "1"));
    host.state.config.buildSeconds = step;
    host.state.config.lives = 1;
    assert(host.state.Action(1, "start", ""));
    waitFor([&] {
        return std::ranges::all_of(guests, [](const auto &_guest) { return _guest.state.phase == Phase::Fight; });
    });

    auto &guest = guests.front();
    const auto local = guest.net.GetLocalClientId();
    guest.StageInput({});
    waitFor([&] { return guest.PredictedFeet(0).has_value(); });
    assert(!guest.LatestCameraFeet());

    for (auto &[id, player] : host.state.players)
        if (player.team == 1)
        {
            player.health = 0;
            player.lives = 0;
        }
    host.state.Tick(step);
    assert(host.state.round == 2 && host.state.phase == Phase::Build);

    // Drop the full state during the transition while delivering real movement
    // packets to a client that still has a valid prediction for round one.
    auto motionRevision = Revision(transport, "rtm_move_0");
    auto sendMovement = [&] {
        const auto packet = Wire::Pack(++motionRevision, PlayerMotion::Snapshot(host.state));
        assert(packet.size() == 1);
        transport.PublishGameState("rtm_move_0", packet.front());
        pumpGuests();
    };
    for (int i = 0; i < 60 && !guest.LatestCameraFeet(); ++i)
        sendMovement();
    const auto spawn = guest.LatestCameraFeet();
    assert(guest.state.round == 1 && spawn && !guest.PredictedFeet(0));
    assert(Distance(*spawn, host.state.players.at(local).position) < .001f);

    Detail::MoveIntent move{};
    move.strafe = 1;
    guest.StageInput(move);
    bool forwarded = false;
    for (int i = 0; i < 30; ++i)
    {
        sendMovement();
        transport.Update(step);
        for (const auto &action : transport.ConsumeGameActions())
            if (action.senderClientId == local && action.payload.find(" input ") != std::string::npos)
                forwarded = true;
        assert(host.state.Action(local, "input", FormatInput(move)));
        host.state.Tick(step);
    }
    const auto moving = guest.LatestCameraFeet();
    assert(forwarded && moving && Distance(*moving, *spawn) > .25f);
    assert(guest.state.round == 1 && !guest.PredictedFeet(0));
    const auto &stale = guest.state.players.at(local);
    assert(guest.Motion().Sample(stale, guest.state.phase, guest.state.round).position == stale.position);
    assert(Distance(*moving, stale.position) > .25f);
    waitFor([&] { return guest.state.round == 2 && guest.PredictedFeet(0).has_value(); });
    assert(!guest.LatestCameraFeet());

    // Accumulate terrain across three rounds and keep the movement stream
    // independent of the larger full snapshot.
    host.state.config.buildSeconds = 10;
    host.state.phase = Phase::Fight;
    for (auto &[id, player] : host.state.players)
        if (player.team == 0)
            player.health = player.lives = 0;
    for (int i = 0; i < 36; ++i)
    {
        Block block{};
        block.owner = 1;
        block.kind = i == 35 ? 5 : 1;
        block.x = 200.12543f + i * 2.4271f;
        block.y = .6172953f;
        block.z = 181.54137f + i;
        block.rotation = 12.36175f + i;
        block.normal = SafeNormalize(Vec3{.213654f, .952728f, .171562f});
        host.state.blocks.push_back(block);
    }
    updateLastGuest = false;
    const auto beforeRoundThree = Revision(transport, "rtm_chunk_0");
    pump();
    assert(host.state.round == 3 && host.state.phase == Phase::Build);
    assert(Revision(transport, "rtm_chunk_0") == beforeRoundThree + 1);
    waitFor([&] { return guest.state.round == 3 && !guest.state.blocks.empty(); });
    assert(guest.state.blocks.size() < 36 && guests.back().state.blocks.empty());
    assert(!guest.PredictedFeet(0));
    updateLastGuest = true;
    waitFor([&] {
        return std::ranges::all_of(guests, [](const auto &_guest) {
            return _guest.state.round == 3 && _guest.state.blocks.size() == 36;
        }) && guest.PredictedFeet(0).has_value();
    });
    auto published = host.state;
    PlacementSnapshot placements{1, 0};
    waitFor([&] {
        return published.Restore(PublishedSnapshot(transport), &placements) && placements.firstPlacement == 36;
    });
    const auto payloadSize = PublishedSnapshot(transport).size();
    assert(payloadSize * 2 < host.state.Snapshot().size());

    host.state.blocks.back().pickupAvailable = false;
    waitFor([&] {
        return std::ranges::all_of(guests, [](const auto &_guest) {
            return !_guest.state.blocks.back().pickupAvailable;
        });
    });
    assert(published.Restore(PublishedSnapshot(transport), &placements) && placements.firstPlacement == 36);
    const auto motionBefore = Revision(transport, "rtm_move_0");
    const auto fullBefore = Revision(transport, "rtm_chunk_0");
    const auto cameraBefore = guest.PredictedFeet(0);
    assert(cameraBefore);
    for (int i = 0; i < 120; ++i)
        pump();
    const auto fullSent = Revision(transport, "rtm_chunk_0") - fullBefore;
    const auto cameraAfter = guest.PredictedFeet(0);
    assert(Revision(transport, "rtm_move_0") == motionBefore + 120);
    assert(fullSent == 60);
    assert(cameraAfter && Distance(*cameraBefore, *cameraAfter) > 1);
    std::cout << "Four-player round three: 120 movement updates and " << fullSent
              << " snapshots per simulated second, with 36 placements cached on each client\n";

    assert(host.state.Action(1, "return", ""));
    waitFor([&] {
        return std::ranges::all_of(guests, [](const auto &_guest) {
            return _guest.state.phase == Phase::Lobby && _guest.state.blocks.empty();
        });
    });
}
void CheckLatePickup()
{
    using namespace Canis;
    using namespace std::chrono_literals;
    constexpr float step = 1.f / PlayerMotion::tickRate;
    constexpr auto scene = "assets/native_arena.scene";
    App app;
    NetworkGame host(app.GetNetwork());
    NetworkSession firstSession(app), lateSession(app), afterSession(app);
    NetworkGame first(firstSession), late(lateSession), after(afterSession);
    std::array<NetworkGame *, 3> guests{&first, &late, &after};
    const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
    auto port = static_cast<std::uint16_t>(40000 + seed % 20000);
    for (int attempt = 0; attempt < 16 && !host.net.Host(port, "Host", scene); ++attempt)
        ++port;
    assert(host.net.IsHost());
    assert(first.net.Join("127.0.0.1", port, "First", scene));

    auto waitFor = [&](auto _condition) {
        for (int attempts = 0; attempts < 1000 && !_condition(); ++attempts)
        {
            std::this_thread::sleep_for(1ms);
            host.net.Update(step);
            host.Update(step);
            for (auto *guest : guests)
            {
                guest->net.Update(step);
                guest->Update(step);
            }
        }
        assert(_condition());
    };

    waitFor([&] { return first.net.GetLocalClientId() && first.state.players.size() == 2; });
    first.Send("ready", "1");
    waitFor([&] { return host.state.players.at(first.net.GetLocalClientId()).ready; });
    host.Send("start");
    waitFor([&] { return first.state.phase == Phase::Build; });

    Detail::MoveIntent aim;
    aim.pitch = -.5f;
    first.StageInput(aim);
    first.Send(std::string(ConstructionRequests::select.name), ConstructionRequests::select.Encode(5));
    waitFor([&] {
        const auto &player = host.state.players.at(first.net.GetLocalClientId());
        return player.building == 5 && player.input.pitch < -.4f;
    });
    first.Send(std::string(ConstructionRequests::place.name), ConstructionRequests::place.Encode());
    waitFor([&] { return first.state.blocks.size() == 1 && first.state.blocks.front().pickupAvailable; });

    assert(late.net.Join("127.0.0.1", port, "Late", scene));
    waitFor([&] {
        return late.net.GetLocalClientId() && late.state.blocks.size() == 1 &&
               late.state.blocks.front().pickupAvailable;
    });
    assert(late.PlacementGeneration() == first.PlacementGeneration());
    assert(late.state.blocks.front().kind == 5);
    assert(!late.state.players.contains(late.net.GetLocalClientId()));

    const auto &block = host.state.blocks.front();
    auto &collector = host.state.players.at(1);
    collector.position = {block.x, block.y, block.z};
    collector.health = 25;
    waitFor([&] { return !late.state.blocks.front().pickupAvailable && late.state.players.at(1).health == 65; });
    assert(host.state.players.at(1).health == 65);

    assert(after.net.Join("127.0.0.1", port, "After", scene));
    waitFor([&] {
        return after.net.GetLocalClientId() && after.state.blocks.size() == 1 &&
               !after.state.blocks.front().pickupAvailable;
    });
    assert(after.state.players.at(1).health == 65);
}

void CheckDepartures(std::uint16_t _relayPort)
{
    using namespace Canis;
    using namespace std::chrono_literals;
    constexpr float step = 1.f / PlayerMotion::tickRate;
    constexpr auto scene = "assets/native_arena.scene";
    App app;
    NetworkGame host(app.GetNetwork());
    NetworkSession greenSession(app), blueSession(app), lastSession(app);
    NetworkGame green(greenSession), blue(blueSession), last(lastSession);
    std::array<NetworkGame *, 3> guests{&green, &blue, &last};
    const auto seed = std::chrono::steady_clock::now().time_since_epoch().count();
    auto port = static_cast<std::uint16_t>(40000 + seed % 20000);
    if (_relayPort)
        assert(host.net.HostRelay("127.0.0.1", _relayPort, "Host", scene, 4));
    else
        for (int attempt = 0; attempt < 16 && !host.net.Host(port, "Host", scene); ++attempt)
            ++port;
    assert(host.net.IsHost());

    auto waitFor = [&](auto _condition) {
        for (int attempts = 0; attempts < 1500 && !_condition(); ++attempts)
        {
            std::this_thread::sleep_for(1ms);
            host.net.Update(step);
            host.Update(step);
            for (auto *guest : guests)
            {
                guest->net.Update(step);
                guest->Update(step);
            }
        }
        assert(_condition());
    };

    auto join = [&](NetworkGame &_guest, const char *_name, std::size_t _size) {
        if (_relayPort)
        {
            waitFor([&] { return host.net.GetLobbyCode() != 0; });
            assert(_guest.net.JoinRelay("127.0.0.1", host.net.GetLobbyCode(), _relayPort, _name, scene));
        }
        else
            assert(_guest.net.Join("127.0.0.1", port, _name, scene));
        waitFor([&] { return _guest.net.GetLocalClientId() && _guest.state.players.size() == _size; });
    };

    waitFor([&] { return host.state.players.size() == 1; });
    host.Send("start");
    waitFor([&] { return host.rejected > 0; });
    assert(host.state.phase == Phase::Lobby);

    join(last, "Silent guest", 2);
    waitFor([&] { return last.net.GetPlayers().size() == 2; });
    const auto silentId = last.net.GetLocalClientId();
    // Stop pumping the guest, without sending BYE or asking the relay to remove it.
    for (int i = 0; i < 4; ++i)
    {
        std::this_thread::sleep_for(1ms);
        host.net.Update(step);
    }
    host.net.Update(13.f);
    waitFor([&] { return host.state.players.size() == 1 && last.net.IsOffline(); });
    const auto &timeoutReason = last.net.GetLastNetworkError();
    assert(timeoutReason == "You lost connection to the host" ||
           (!_relayPort && timeoutReason == "Host timed out"));
    const auto expired = host.net.ConsumeDepartedPlayers();
    assert(expired.size() == 1 && expired.front().id == silentId);
    last.Reset();

    join(green, "First green", 2);
    join(blue, "Second blue", 3);
    join(last, "Last green", 4);
    const auto firstId = green.net.GetLocalClientId();
    const auto lastId = last.net.GetLocalClientId();
    green.net.Disconnect();
    waitFor([&] {
        return host.state.players.size() == 3 && blue.state.players.size() == 3 &&
               blue.net.GetPlayers().size() == 3;
    });
    assert(!host.state.players.contains(firstId) && !blue.state.players.contains(firstId));
    auto hostDepartures = host.net.ConsumeDepartedPlayers();
    auto guestDepartures = blue.net.ConsumeDepartedPlayers();
    assert(hostDepartures.size() == 1 && hostDepartures.front().id == firstId);
    assert(guestDepartures.size() == 1 && guestDepartures.front().id == firstId);

    auto start = [&] {
        for (auto *guest : guests)
            if (guest->net.IsClient())
                guest->Send("ready", "1");
        waitFor([&] {
            return std::ranges::all_of(host.state.players, [](const auto &_row) { return _row.second.ready; });
        });
        host.Send("start");
        waitFor([&] { return blue.state.phase == Phase::Build || blue.state.phase == Phase::Fight; });
    };
    start();
    assert(blue.state.phase == Phase::Build);
    last.net.Disconnect();
    waitFor([&] { return blue.state.EndedByForfeit(); });
    assert(host.state.EndedByForfeit() && host.state.winner == 0 && blue.state.winner == 0);
    assert(!blue.state.players.contains(lastId) && blue.state.wins[0] == 0);

    host.Send("return");
    waitFor([&] { return blue.state.phase == Phase::Lobby; });
    green.Reset();
    last.Reset();
    join(green, "Returning green", 3);
    join(last, "New green", 4);
    assert(green.net.GetLocalClientId() != firstId);
    host.state.config.buildSeconds = .1f;
    start();
    waitFor([&] { return blue.state.phase == Phase::Fight; });

    Projectile departingMissile;
    departingMissile.owner = green.net.GetLocalClientId();
    departingMissile.direction = {0, 0, -1};
    host.state.projectiles.push_back(departingMissile);
    green.net.Disconnect();
    waitFor([&] { return host.state.players.size() == 3 && blue.state.players.size() == 3; });
    assert(host.state.phase == Phase::Fight && blue.state.phase == Phase::Fight);
    assert(host.state.projectiles.empty());

    last.net.Disconnect();
    waitFor([&] { return blue.state.EndedByForfeit(); });
    assert(blue.state.winner == 0 && blue.state.wins[0] == 0);
    host.net.Disconnect();
    waitFor([&] { return blue.net.IsOffline(); });
    assert(!blue.net.GetLastNetworkError().empty());
}

}
int main(int argc, char **argv)
{
    CheckInterpolation();
    CheckLocalPrediction();
    CheckRoundTwoCamera();
    CheckLatePickup();
    CheckDepartures(argc > 1 ? static_cast<std::uint16_t>(std::stoi(argv[1])) : 0);
    Canis::App app;
    auto &net = app.GetNetwork();
    NetworkGame game(net);
    assert(net.Host(0, "Host", "assets/native_arena.scene"));
    game.Update(1.f / 60);
    assert(game.state.players.size() == 1);
    game.state.phase = Phase::Build;
    game.state.remaining = 40;
    auto &player = game.state.players.at(1);
    player.position = {0, 0, 6};
    player.selected = player.primary = 5;
    player.weapon = {1000, 0, 0};
    // Invalid numeric framing must not poison the host's later action sequence.
    for (auto bad : {"2 R -1 return -", "2 R 18446744073709551615 return -", "2 R 1 ready zz",
                     "2 R 1.5 return -", "2 R 1 return - extra"})
        net.SendGameAction("rtm2", bad);
    net.SendGameAction("rtm2", "2 R 1 place 3220332030"); // '2 3 0'
    net.SendGameAction("rtm2", "2 R 1 place 3220332030"); // exact replay
    game.Update(1.f / 60);
    std::cerr << "bridge initial rejected=" << game.rejected << " blocks=" << game.state.blocks.size()
              << "\n";
    assert(game.rejected == 5);
    assert(game.state.blocks.size() == 1 && player.builds == 2);
    net.SendGameAction("rtm2", "2 R 1 place 32202d332030"); // same seq, changed payload
    net.SendGameAction("rtm2", "2 R 2 health 393939");      // cannot author health
    net.SendGameAction("rtm2", "2 I 1 input 6e616e203020302030203120302030");
    game.Update(1.f / 60);
    assert(game.state.blocks.size() == 1 && player.health == 100);
    assert(game.rejected == 7);
    // Two frame rates exercise accumulated substeps and catch-up.
    const auto beforeMotion = Revision(net, "rtm_move_0");
    const auto beforeSnapshot = Revision(net, "rtm_chunk_0");
    for (int i = 0; i < 240; ++i)
        game.Update(1.f / 240.f);
    assert(Revision(net, "rtm_move_0") == beforeMotion + 120);
    assert(Revision(net, "rtm_chunk_0") == beforeSnapshot + 60);
    for (int i = 0; i < 60; ++i)
        game.Update(1.f / 60.f);
    assert(Revision(net, "rtm_move_0") == beforeMotion + 240);
    assert(Revision(net, "rtm_chunk_0") == beforeSnapshot + 120);
    // Unreliable input sequence 100 must not suppress reliable action sequence 3.
    net.SendGameAction("rtm2", "2 I 100 input 30203020302030203020302030");
    net.SendGameAction("rtm2", "2 R 3 place 32202d332030");
    game.Update(1.f / 60);
    assert(game.state.blocks.size() == 2 && player.builds == 1);
    std::string ack;
    assert(net.TryGetGameState("rtm_ack_1", ack) && ack == "3");
    game.Send("health", "999");
    game.Update(1.f / 60);
    for (int i = 0; i < 90; ++i)
        game.Update(1.f / 60);
    assert(game.deliveryFailures == 0 && player.health == 100);
    std::cout << "PASS real Canis bridge: malformed/overflow/NaN/health rejection, replay idempotence, "
                 "separate input/action sequences, cumulative ack\n";
}
