#include <Canis/App.hpp>
#include <RigTheMap/NetworkGame.hpp>
#include <cassert>
#include <iostream>
#include <sstream>
namespace
{
std::uint64_t Revision(Canis::NetworkSession &_net)
{
    std::string chunk, version;
    std::uint64_t revision = 0;
    assert(_net.TryGetGameState("rtm_move_0", chunk));
    std::istringstream packet(chunk);
    assert(packet >> version >> revision);
    return revision;
}

void CheckInterpolation()
{
    using namespace RigTheMap;
    Simulation state;
    assert(state.Add(1, "Host"));
    auto &player = state.players.at(1);
    PlayerMotion motion;

    player.position = {0, 0, 0};
    player.input.yaw = Canis::TAU - .1f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 10));
    player.position.x = .1f;
    player.input.yaw = .1f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 11));
    player.position.x = .2f;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 12));

    motion.Advance(2.f / PlayerMotion::tickRate);
    auto remote = motion.Sample(player, state.phase, state.round, false);
    auto local = motion.Sample(player, state.phase, state.round, true);
    assert(Canis::Abs(remote.position.x - .05f) < .001f);
    assert(Canis::Abs(local.position.x - .15f) < .001f);
    assert(Canis::Abs(Canis::Remainder(remote.input.yaw, Canis::TAU)) < .001f);

    player.position = {20, 0, 0};
    ++player.deaths;
    assert(motion.Restore(PlayerMotion::Snapshot(state), 13));
    assert(motion.Sample(player, state.phase, state.round, false).position == player.position);

    state.phase = Phase::Build;
    player.position = {0, 0, -20};
    assert(motion.Restore(PlayerMotion::Snapshot(state), 14));
    assert(motion.Sample(player, state.phase, state.round, true).position == player.position);
}

void CheckLocalPrediction()
{
    using namespace Canis;
    using namespace RigTheMap;
    constexpr float step = 1.f / 60.f;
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
}
int main()
{
    CheckInterpolation();
    CheckLocalPrediction();
    Canis::App app;
    auto &net = app.GetNetwork();
    RigTheMap::NetworkGame game(net);
    assert(net.Host(0, "Host", "assets/RigTheMap/native_arena.scene"));
    game.Update(1.f / 60);
    assert(game.state.players.size() == 1);
    game.state.phase = RigTheMap::Phase::Build;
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
    // Let the actual StrateGun placement cooldown expire, publishing on every fixed tick.
    const auto before = Revision(net);
    for (int i = 0; i < 65; ++i)
        game.Update(1.f / 60);
    assert(Revision(net) == before + 65);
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
