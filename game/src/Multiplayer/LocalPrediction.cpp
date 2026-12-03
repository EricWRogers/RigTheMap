#include <Multiplayer/LocalPrediction.hpp>
#include <Simulation.hpp>

using namespace Canis;

void LocalPrediction::Apply(const Simulation &_match, const Command &_command)
{
    m_player.input = _command.input;
    _match.PredictMovement(m_player, _command.deltaTime);
}

void LocalPrediction::Confirm(const Simulation &_match, const Player &_player, std::uint64_t _acknowledged)
{
    const bool continuous = m_phase == _match.phase && m_round == _match.round && m_player.id == _player.id &&
                            m_player.deaths == _player.deaths && m_player.health > 0 && _player.health > 0;
    const auto previous = m_player.position + m_correction;
    m_phase = _match.phase;
    m_round = _match.round;
    m_player = _player;
    if (!continuous)
    {
        m_pending.clear();
        m_correction = {};
        m_renderRemainder = 0;
        return;
    }

    while (!m_pending.empty() && m_pending.front().sequence <= _acknowledged)
        m_pending.pop_front();
    for (const auto &command : m_pending)
        Apply(_match, command);

    const auto error = previous - m_player.position;
    m_correction = Length(error) < .65f ? error : Vec3{0};
}

void LocalPrediction::Step(const Simulation &_match, std::uint64_t _sequence, Detail::MoveIntent _input,
                           float _deltaTime)
{
    if (!m_player.id || m_player.health <= 0 || m_phase != _match.phase || m_round != _match.round)
        return;

    m_step = _deltaTime;
    m_renderRemainder -= _deltaTime;
    m_pending.push_back({_sequence, _input, _deltaTime});
    // Keep roughly half a second of unacknowledged moves.
    if (m_pending.size() > 64)
        m_pending.pop_front();
    Apply(_match, m_pending.back());
}

std::optional<Vec3> LocalPrediction::View(const Simulation &_match, Detail::MoveIntent _input, float _deltaTime)
{
    if (!m_player.id || m_player.health <= 0 || m_phase != _match.phase || m_round != _match.round)
        return std::nullopt;

    const float dt = Clamp(_deltaTime, 0.f, .1f);
    m_renderRemainder = Clamp(m_renderRemainder + dt, 0.f, m_step);
    m_correction *= Exp(-18.f * dt);

    // Render the fractional part of the next step, using the latest input.
    // Keep this sample out of the fixed-step history and out of match state.
    auto next = m_player;
    next.input = _input;
    _match.PredictMovement(next, m_step);
    Vec3 position;
    Lerp(position, m_player.position, next.position, m_renderRemainder / m_step);
    return position + m_correction;
}
