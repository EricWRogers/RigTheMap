#include <Player/PlayerMotion.hpp>
#include <Simulation.hpp>
#include <algorithm>
#include <bit>
#include <limits>

using namespace Canis;

namespace
{
constexpr double interpolationDelayTicks = 2; // About 16.7 ms at 120 Hz.
constexpr std::size_t headerBytes = 2;
constexpr std::size_t playerBytes = 29;
constexpr std::size_t maxPlayers = 32;

// Fixed-width little-endian values keep the movement stream independent of
// platform byte order and small enough for two relay-safe chunks at 32 players.
void Write(std::string &_packet, std::uint32_t _value)
{
    for (int shift = 0; shift < 32; shift += 8)
        _packet.push_back(static_cast<char>(_value >> shift));
}

std::uint32_t Read(std::string_view &_packet)
{
    std::uint32_t value = 0;
    for (int byte = 0; byte < 4; ++byte)
        value |= std::uint32_t(static_cast<unsigned char>(_packet[byte])) << (byte * 8);
    _packet.remove_prefix(4);
    return value;
}
} // namespace

PlayerMotion::Frame PlayerMotion::Capture(const Simulation &_match, double _tick)
{
    Frame frame{_tick, {}};
    frame.players.reserve(_match.players.size());
    for (const auto &[id, player] : _match.players)
        frame.players.push_back({id, {player.position, player.input, player.grounded},
                                 player.team, player.deaths, player.health > 0});
    return frame;
}

void PlayerMotion::Record(const Simulation &_match, double _tick)
{
    Append(Capture(_match, _tick), _match.phase, _match.round);
}

std::string PlayerMotion::Snapshot(const Simulation &_match)
{
    std::string packet;
    packet.reserve(headerBytes + _match.players.size() * playerBytes);
    packet.push_back(static_cast<char>(_match.phase));
    packet.push_back(static_cast<char>(_match.round));
    for (const auto &[id, player] : _match.players)
    {
        Write(packet, id);
        Write(packet, static_cast<std::uint32_t>(player.deaths));
        Write(packet, std::bit_cast<std::uint32_t>(player.position.x));
        Write(packet, std::bit_cast<std::uint32_t>(player.position.y));
        Write(packet, std::bit_cast<std::uint32_t>(player.position.z));
        Write(packet, std::bit_cast<std::uint32_t>(player.input.yaw));
        Write(packet, std::bit_cast<std::uint32_t>(player.input.pitch));
        const bool moving = Abs(player.input.forward) > .4f || Abs(player.input.strafe) > .4f;
        const unsigned flags = unsigned(player.team) | (unsigned(player.health > 0) << 1) |
                               (unsigned(player.grounded) << 2) | (unsigned(moving) << 3) |
                               (unsigned(player.input.sprint) << 4);
        packet.push_back(static_cast<char>(flags));
    }
    return packet;
}

bool PlayerMotion::Restore(std::string_view _snapshot, double _tick)
{
    if (_snapshot.size() < headerBytes || _snapshot.size() > headerBytes + maxPlayers * playerBytes ||
        (_snapshot.size() - headerBytes) % playerBytes != 0)
        return false;
    const auto phase = static_cast<unsigned char>(_snapshot[0]);
    const auto round = static_cast<unsigned char>(_snapshot[1]);
    if (phase > unsigned(Phase::Over) || round < 1 || round > 3)
        return false;
    _snapshot.remove_prefix(headerBytes);

    Frame frame{_tick, {}};
    frame.players.reserve(_snapshot.size() / playerBytes);
    std::uint32_t previous = 0;
    while (!_snapshot.empty())
    {
        const auto id = Read(_snapshot);
        const auto deaths = Read(_snapshot);
        PlayerPose pose;
        pose.position.x = std::bit_cast<float>(Read(_snapshot));
        pose.position.y = std::bit_cast<float>(Read(_snapshot));
        pose.position.z = std::bit_cast<float>(Read(_snapshot));
        pose.input.yaw = std::bit_cast<float>(Read(_snapshot));
        pose.input.pitch = std::bit_cast<float>(Read(_snapshot));
        const auto flags = static_cast<unsigned char>(_snapshot.front());
        _snapshot.remove_prefix(1);
        if (id <= previous || deaths > std::numeric_limits<int>::max() || flags > 31 ||
            !IsFinite(pose.position) || Abs(pose.position.x) > 100000 ||
            Abs(pose.position.y) > 100000 || Abs(pose.position.z) > 100000 ||
            !IsFinite(pose.input.yaw) || Abs(pose.input.yaw) > 6.284f ||
            !IsFinite(pose.input.pitch) || Abs(pose.input.pitch) > 1.5f)
            return false;

        pose.grounded = (flags & 4) != 0;
        pose.input.forward = (flags & 8) != 0 ? 1.f : 0.f;
        pose.input.sprint = (flags & 16) != 0;
        frame.players.push_back({id, pose, flags & 1, static_cast<int>(deaths), (flags & 2) != 0});
        previous = id;
    }

    Append(std::move(frame), static_cast<Phase>(phase), round);
    return true;
}

void PlayerMotion::Append(Frame _frame, Phase _phase, int _round)
{
    if (_phase != m_phase || _round != m_round)
        m_frames.clear();
    m_phase = _phase;
    m_round = _round;
    if (m_frames.empty())
        m_renderTick = _frame.tick - interpolationDelayTicks;
    else if (_frame.tick <= m_frames.back().tick)
        m_frames.pop_back();

    m_frames.push_back(std::move(_frame));
    if (m_frames.size() > PlayerMotion::tickRate / 5)
        m_frames.pop_front();
}

void PlayerMotion::Advance(float _deltaTime)
{
    if (m_frames.empty())
        return;
    const double latest = m_frames.back().tick;
    // Small speed corrections absorb arrival jitter between snapshots.
    const float drift = static_cast<float>(latest - interpolationDelayTicks - m_renderTick);
    const float speed = Clamp(1.f + drift * .075f, .75f, 1.25f);
    m_renderTick = std::clamp(m_renderTick + _deltaTime * tickRate * speed,
                              latest - 3 * interpolationDelayTicks, latest);
}

const PlayerMotion::SampledPlayer *PlayerMotion::Find(const Frame &_frame, std::uint32_t _id)
{
    auto it = std::ranges::lower_bound(_frame.players, _id, {}, &SampledPlayer::id);
    return it != _frame.players.end() && it->id == _id ? &*it : nullptr;
}

bool PlayerMotion::MatchesLatest(const Player &_player, Phase _phase, int _round) const
{
    if (m_frames.empty() || _phase != m_phase || _round != m_round)
        return false;
    const auto *latest = Find(m_frames.back(), _player.id);
    return latest && latest->deaths == _player.deaths && latest->team == _player.team &&
           latest->alive == (_player.health > 0);
}

bool PlayerMotion::CanMove(std::uint32_t _id) const
{
    if (m_frames.empty() || (m_phase != Phase::Build && m_phase != Phase::Fight))
        return false;
    const auto *latest = Find(m_frames.back(), _id);
    return latest && latest->alive;
}

std::optional<Vec3> PlayerMotion::LatestFeet(std::uint32_t _id) const
{
    if (!m_frames.empty())
        if (const auto *latest = Find(m_frames.back(), _id))
            return latest->pose.position;
    return std::nullopt;
}

PlayerPose PlayerMotion::Sample(const Player &_player, Phase _phase, int _round) const
{
    const PlayerPose current{_player.position, _player.input, _player.grounded};
    if (!MatchesLatest(_player, _phase, _round))
        return current;

    const double tick = m_renderTick;
    auto right = std::ranges::upper_bound(m_frames, tick, {}, &Frame::tick);
    if (right == m_frames.end())
        --right;
    const auto left = right == m_frames.begin() || tick >= right->tick ? right : std::prev(right);
    const auto *from = Find(*left, _player.id);
    const auto *to = Find(*right, _player.id);
    const auto sameLife = [&](const SampledPlayer *_p) {
        return _p && _p->deaths == _player.deaths && _p->team == _player.team &&
               _p->alive == (_player.health > 0);
    };
    const auto *latest = Find(m_frames.back(), _player.id);
    if (!sameLife(from) || !sameLife(to) || Distance(from->pose.position, to->pose.position) > 2.f ||
        Distance(to->pose.position, latest->pose.position) > 2.f)
        return latest->pose;
    if (left == right)
        return from->pose;

    const float weight = static_cast<float>((tick - left->tick) / (right->tick - left->tick));
    auto pose = weight < .5f ? from->pose : to->pose;
    Lerp(pose.position, from->pose.position, to->pose.position, weight);
    pose.input.yaw = from->pose.input.yaw +
                     Remainder(to->pose.input.yaw - from->pose.input.yaw, TAU) * weight;
    pose.input.pitch = Lerp(from->pose.input.pitch, to->pose.input.pitch, weight);
    return pose;
}
