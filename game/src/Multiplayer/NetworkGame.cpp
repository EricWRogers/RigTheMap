#include <Multiplayer/NetworkGame.hpp>
#include <MatchDirector.hpp>
#include <cmath>
#include <sstream>
using namespace Canis;

namespace
{
constexpr double snapshotBytesPerSecond = 192000;
// Approximate the game-state prefix, relay envelope and UDP/IP headers.
constexpr std::size_t snapshotPacketOverhead = 100;
constexpr auto placementAck = "rtm_placement_ack";

std::string AckKey(uint32_t _id)
{
    return "rtm_ack_" + std::to_string(_id);
}
std::string ChunkKey(size_t _i)
{
    return "rtm_chunk_" + std::to_string(_i);
}
constexpr std::size_t motionChunks = 2;
std::string MotionKey(size_t _i)
{
    return "rtm_move_" + std::to_string(_i);
}
} // namespace
std::string FormatInput(const Detail::MoveIntent &_input)
{
    std::ostringstream intent;
    intent << _input.forward << ' ' << _input.strafe << ' ' << _input.yaw << ' ' << _input.pitch << ' '
           << _input.fire << ' ' << _input.jump << ' ' << _input.sprint;
    return intent.str();
}

void NetworkGame::StageInput(Detail::MoveIntent _input)
{
    m_inputBuffer.Stage(_input, [](Detail::MoveIntent _latest, const Detail::MoveIntent &_pending) {
        _latest.jump = _latest.jump || _pending.jump;
        _latest.fire = _latest.fire || _pending.fire;
        return _latest;
    });
}

bool NetworkGame::PredictionReady() const
{
    return m_confirmedRevision && m_tick - m_confirmedTick <= .35 * PlayerMotion::tickRate &&
           state.blocks.size() == m_receivedPlacements.totalPlacements;
}

std::optional<Vec3> NetworkGame::PredictedFeet(float _deltaTime)
{
    if (!net.IsClient() || !PredictionReady() || HasNewerMovement(net.GetLocalClientId()) ||
        (state.phase != Phase::Build && state.phase != Phase::Fight))
        return std::nullopt;
    return m_prediction.View(state, m_inputBuffer.Peek(), _deltaTime);
}

bool NetworkGame::HasNewerMovement(std::uint32_t _local) const
{
    if (!m_motionRevision || m_lastMotionTick < m_lastSnapshotTick ||
        m_tick - m_lastMotionTick > .2 * PlayerMotion::tickRate)
        return false;

    const auto player = state.players.find(_local);
    return player == state.players.end() || !m_motion.MatchesLatest(player->second, state.phase, state.round);
}

std::optional<Vec3> NetworkGame::LatestCameraFeet() const
{
    const auto local = net.GetLocalClientId();
    if (net.IsClient() && HasNewerMovement(local))
        return m_motion.LatestFeet(local);
    return std::nullopt;
}

void NetworkGame::UpdatePrediction(std::uint32_t _local, float _deltaTime)
{
    if (!m_inputBuffer.HasInput())
        return;
    const auto player = state.players.find(_local);
    const bool newerMovement = HasNewerMovement(_local);
    const bool canPredict = !newerMovement && player != state.players.end() && player->second.health > 0 &&
                            (state.phase == Phase::Build || state.phase == Phase::Fight);
    if (!canPredict)
    {
        m_prediction = {};
        m_confirmedRevision = 0;
        if (!newerMovement || !m_motion.CanMove(_local))
        {
            m_inputBuffer.DiscardPending();
            return;
        }
    }

    std::string ack, revisionText;
    std::uint64_t revision;
    if (canPredict && m_received > m_confirmedRevision && net.TryGetGameState("rtm_prediction", ack))
    {
        std::istringstream packet(ack);
        if (packet >> revisionText && Wire::ReadSequence(revisionText, revision) && revision == m_received)
            for (const auto &entry : state.players)
            {
                std::string sequenceText;
                std::uint64_t sequence;
                if (!(packet >> sequenceText) || !Wire::ReadSequence(sequenceText, sequence))
                    break;
                if (entry.first == _local)
                {
                    if (sequence <= m_inputSequence)
                    {
                        // After a long snapshot gap, resume from the host instead of replaying stale inputs.
                        if (!PredictionReady())
                            m_prediction = {};
                        m_prediction.Confirm(state, player->second, sequence);
                        m_confirmedRevision = revision;
                        m_confirmedTick = m_tick;
                    }
                    break;
                }
            }
    }

    const auto input = m_inputBuffer.Take();
    Send("input", FormatInput(input));
    if (PredictionReady())
        m_prediction.Step(state, m_inputSequence, input, _deltaTime);
}

void NetworkGame::Reset()
{
    state = Simulation{};
    m_inputSequence = m_revision = m_received = 0;
    m_accumulator = 0;
    m_assemblyAge = 0;
    m_nextSnapshotTick = 0;
    m_snapshotPhase = Phase::Lobby;
    m_snapshotRound = 0;
    m_placementEpoch = 1;
    m_placementCount = 0;
    m_placementAcks.clear();
    m_receivedPlacements = {};
    m_nextPlacementAckTick = 0;
    m_tick = m_lastMotionTick = m_lastSnapshotTick = 0;
    m_motionRevision = 0;
    m_motionAssembly = {};
    m_motion = {};
    m_inputBuffer = {};
    m_prediction = {};
    m_confirmedRevision = 0;
    m_confirmedTick = 0;
    rejected = deliveryFailures = 0;
    m_sequences.clear();
    m_inputs.clear();
    m_inputAge.clear();
    m_commands = {};
    m_assembly = {};
}
void NetworkGame::Send(const std::string &_action, const std::string &_payload)
{
    if (net.IsOffline() || !net.GetLocalClientId())
        return;
    if (_action.empty() || _action.size() > 16 || _payload.size() > 160 ||
        _action.find_first_not_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos)
    {
        ++deliveryFailures;
        return;
    }
    if (_action == "input")
    {
        net.SendGameAction("rtm2", "2 I " + std::to_string(++m_inputSequence) + " input " + Wire::EncodeToken(_payload));
        return;
    }
    if (!m_commands.Enqueue(_action, _payload))
        ++deliveryFailures;
}
void NetworkGame::Update(float _deltaTime)
{
    if (net.IsOffline() || !IsFinite(_deltaTime) || _deltaTime <= 0 || _deltaTime > .25f)
        return;
    // Wait for WELCOME to assign a local client ID before starting the clock.
    const auto local = net.GetLocalClientId();
    if (!local)
        return;

    constexpr double step = 1.0 / PlayerMotion::tickRate;
    m_accumulator += _deltaTime;
    while (m_accumulator >= step)
    {
        m_accumulator -= step;
        Tick(static_cast<float>(step), local);
    }
}

void NetworkGame::AcknowledgePlacements(std::uint32_t _sender, const std::string &_payload)
{
    if (_payload.size() > 32)
        return;
    std::istringstream in(_payload);
    std::string epochText, countText, extra;
    std::uint64_t epoch, count;
    if (in >> epochText >> countText && !(in >> extra) && Wire::ReadSequence(epochText, epoch) &&
        Wire::ReadSequence(countText, count) && epoch == m_placementEpoch && count <= state.blocks.size())
    {
        auto &acknowledged = m_placementAcks[_sender];
        acknowledged = Max(acknowledged, static_cast<std::size_t>(count));
    }
}

void NetworkGame::Tick(float _deltaTime, std::uint32_t _local)
{
    ++m_tick;
    UpdateCommands(_deltaTime, _local);
    if (net.IsHost())
        UpdateHost(_deltaTime, _local);
    else
        UpdateGuest(_deltaTime, _local);
}

void NetworkGame::UpdateCommands(float _deltaTime, std::uint32_t _local)
{
    std::string ack;
    std::uint64_t acknowledged;
    if (net.TryGetGameState(AckKey(_local), ack) && Wire::ReadSequence(ack, acknowledged))
        m_commands.Acknowledge(acknowledged);

    if (const auto *command = m_commands.Update(_deltaTime, deliveryFailures))
        net.SendGameAction("rtm2", "2 R " + std::to_string(command->sequence) + " " + command->name + " " +
                                       (command->payload.empty() ? "-" : Wire::EncodeToken(command->payload)));
}

void NetworkGame::UpdateHost(float _deltaTime, std::uint32_t _local)
{
    const auto connected = UpdateRoster();
    ApplyCommands(connected, _local);
    ExpireInputs(_deltaTime);
    state.Tick(_deltaTime);
    PublishSnapshots(connected, _local);
}

std::set<std::uint32_t> NetworkGame::UpdateRoster()
{
    std::set<uint32_t> connected;
    for (auto &p : net.GetPlayers())
        if (p.connected)
        {
            connected.insert(p.id);
            if (!state.players.count(p.id))
                state.Add(p.id, p.name.substr(0, 24));
        }
    std::vector<uint32_t> removed;
    for (auto &[id, p] : state.players)
        if (!connected.count(id))
            removed.push_back(id);
    for (auto id : removed)
    {
        state.Remove(id);
        m_sequences.erase(id);
        m_inputs.erase(id);
        m_inputAge.erase(id);
    }
    if (!removed.empty())
    {
        MatchDirector::OnPlayersLeft(state);
        m_nextSnapshotTick = 0;
    }
    std::erase_if(m_placementAcks, [&](const auto &_ack) { return !connected.contains(_ack.first); });
    return connected;
}

void NetworkGame::ApplyCommands(const std::set<std::uint32_t> &_connected, std::uint32_t _local)
{
    std::map<uint32_t, int> counts;
    for (auto &a : net.ConsumeGameActions())
    {
        if (!_connected.contains(a.senderClientId) || ++counts[a.senderClientId] > 32)
        {
            ++rejected;
            continue;
        }
        if (a.action == placementAck && a.senderClientId != _local)
        {
            AcknowledgePlacements(a.senderClientId, a.payload);
            continue;
        }
        if (a.action != "rtm2" || a.payload.size() > 380 || !state.players.count(a.senderClientId))
        {
            ++rejected;
            continue;
        }
        Wire::TokenReader packet(a.payload);
        const auto version = packet.Read();
        const auto kind = packet.Read();
        const auto sequence = packet.Read();
        const auto command = packet.Read();
        const auto encoded = packet.Read();
        std::string payload;
        std::uint64_t seq;
        if (version != "2" || (kind != "R" && kind != "I") || !Wire::ReadSequence(sequence, seq) || !seq ||
            command.empty() || (kind == "I") != (command == "input") || command.size() > 16 ||
            encoded.empty() || encoded.size() > 320 || !packet.Read().empty() ||
            (encoded != "-" && !Wire::DecodeToken(encoded, payload)))
        {
            ++rejected;
            continue;
        }
        auto &last = kind == "I" ? m_inputs[a.senderClientId] : m_sequences[a.senderClientId];
        if (seq <= last)
        {
            if (kind == "R")
                net.PublishGameState(AckKey(a.senderClientId), std::to_string(last));
            // Reliable duplicate is acknowledged without repeating one-shot effects.
            else
                ++rejected;
            continue;
        }
        if (seq - last > 4096)
        {
            ++rejected;
            continue;
        }
        last = seq;
        auto &player = state.players.at(a.senderClientId);
        // One transport poll can deliver several inputs before we simulate.
        const bool alreadyBuffered = kind == "I" && m_inputAge[a.senderClientId] == 0;
        const bool jump = alreadyBuffered && player.input.jump;
        const bool fire = alreadyBuffered && player.input.fire;
        if ((command == "start" && state.players.size() < 2) ||
            !state.Action(a.senderClientId, command, payload))
            ++rejected;
        else if (kind == "I")
        {
            player.input.jump = player.input.jump || jump;
            player.input.fire = player.input.fire || fire;
            m_inputAge[a.senderClientId] = 0;
        }
        if (kind == "R")
            net.PublishGameState(AckKey(a.senderClientId), std::to_string(last));
    }
}

void NetworkGame::ExpireInputs(float _deltaTime)
{
    for (auto &[id, p] : state.players)
    {
        m_inputAge[id] += _deltaTime;
        if (m_inputAge[id] > .3f)
        {
            p.input.forward = p.input.strafe = 0;
            p.input.fire = p.input.jump = false;
        }
    }
}

void NetworkGame::PublishSnapshots(const std::set<std::uint32_t> &_connected, std::uint32_t _local)
{
    const bool placementsChanged = m_placementCount != state.blocks.size();
    if (state.blocks.size() < m_placementCount)
    {
        ++m_placementEpoch;
        m_placementAcks.clear();
    }
    m_placementCount = state.blocks.size();
    m_motion.Record(state, m_tick);
    auto movement = Wire::Pack(++m_motionRevision, PlayerMotion::Snapshot(state));
    if (movement.empty() || movement.size() > motionChunks)
        ++deliveryFailures;
    else
        for (std::size_t i = 0; i < movement.size(); ++i)
            net.PublishGameState(MotionKey(i), movement[i]);

    static_assert(PlayerMotion::tickRate % snapshotRate == 0);
    constexpr int ticksPerSnapshot = PlayerMotion::tickRate / snapshotRate;
    if (m_tick >= m_nextSnapshotTick || state.phase != m_snapshotPhase || state.round != m_snapshotRound ||
        placementsChanged)
    {
        m_snapshotPhase = state.phase;
        m_snapshotRound = state.round;
        m_nextSnapshotTick = m_tick + ticksPerSnapshot;
        auto firstPlacement = m_placementCount;
        for (const auto id : _connected)
            if (id != _local)
            {
                const auto ack = m_placementAcks.find(id);
                firstPlacement = Min(firstPlacement, ack == m_placementAcks.end() ? 0 : ack->second);
            }
        auto chunks = Wire::Pack(++m_revision, state.NetworkSnapshot({m_placementEpoch, firstPlacement}));
        if (chunks.empty())
            ++deliveryFailures;
        else
        {
            // Each input acknowledgement belongs to this exact authoritative
            // snapshot. Entries follow the same player-ID order as Snapshot().
            std::string confirmed = std::to_string(m_revision);
            for (const auto &entry : state.players)
                confirmed += ' ' + std::to_string(m_inputs[entry.first]);
            net.PublishGameState("rtm_prediction", confirmed);
            std::size_t bytes = confirmed.size() + snapshotPacketOverhead;
            for (std::size_t i = 0; i < chunks.size(); ++i)
            {
                bytes += chunks[i].size() + snapshotPacketOverhead;
                net.PublishGameState(ChunkKey(i), chunks[i]);
            }
            // Keep motion at its fixed rate when a large match snapshot
            // would otherwise occupy most of the outgoing bandwidth.
            const double budgetTicks = bytes * PlayerMotion::tickRate / snapshotBytesPerSecond;
            m_nextSnapshotTick = m_tick + Max(double(ticksPerSnapshot), budgetTicks);
        }
    }
}

void NetworkGame::UpdateGuest(float _dt, std::uint32_t _local)
{
    for (std::size_t i = 0; i < motionChunks; ++i)
    {
        std::string packet, snapshot;
        auto revision = m_motionRevision;
        if (net.TryGetGameState(MotionKey(i), packet) && m_motionAssembly.Accept(packet, revision, snapshot))
        {
            if (m_motion.Restore(snapshot, m_tick))
            {
                m_motionRevision = revision;
                m_lastMotionTick = m_tick;
            }
            else
                ++rejected;
        }
    }

    m_assemblyAge += _dt;
    if (m_assemblyAge > 2)
    {
        m_assembly = {};
        m_assemblyAge = 0;
    }
    for (size_t i = 0; i < Wire::maxChunks; ++i)
    {
        std::string packet, snapshot;
        uint64_t nextRevision = m_received;
        if (net.TryGetGameState(ChunkKey(i), packet) && m_assembly.Accept(packet, nextRevision, snapshot))
        {
            // Restore commits only validated fields and keeps local callbacks.
            const auto previousEpoch = m_receivedPlacements.epoch;
            const auto previousCount = state.blocks.size();
            if (state.Restore(snapshot, &m_receivedPlacements))
            {
                m_received = nextRevision;
                m_lastSnapshotTick = m_tick;
                if (m_receivedPlacements.epoch && m_receivedPlacements.firstPlacement < state.blocks.size() &&
                    (previousEpoch != m_receivedPlacements.epoch || previousCount != state.blocks.size() ||
                     m_tick >= m_nextPlacementAckTick))
                {
                    net.SendGameAction(placementAck, std::to_string(m_receivedPlacements.epoch) + " " +
                                                       std::to_string(state.blocks.size()));
                    m_nextPlacementAckTick = m_tick + .1 * PlayerMotion::tickRate;
                }
                // Older hosts only publish full snapshots. Keep interpolating
                // from those when a separate movement stream is unavailable.
                if (!m_motionRevision || m_tick - m_lastMotionTick > .2 * PlayerMotion::tickRate)
                    m_motion.Record(state, m_tick);
            }
            else
                ++rejected;
            m_assemblyAge = 0;
        }
    }
    UpdatePrediction(_local, _dt);
}
