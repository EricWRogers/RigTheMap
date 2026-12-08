#include <Multiplayer/LocalPrediction.hpp>
#include <Simulation.hpp>

namespace
{
auto SimulateMovement(const Simulation &_match)
{
    return [&_match](Player &_player, const Detail::MoveIntent &_input, float _deltaTime) {
        _player.input = _input;
        _match.PredictMovement(_player, _deltaTime);
    };
}
}

void LocalPrediction::Confirm(const Simulation &_match, const Player &_player, std::uint64_t _acknowledged)
{
    const bool continuous = Matches(_match) && m_playerId == _player.id && m_deaths == _player.deaths &&
                            _player.health > 0;
    m_playerId = _player.id;
    m_deaths = _player.deaths;
    m_alive = _player.health > 0;
    m_phase = _match.phase;
    m_round = _match.round;
    m_movement.Confirm(_player, _acknowledged, continuous, SimulateMovement(_match));
}

bool LocalPrediction::Matches(const Simulation &_match) const
{
    return m_playerId && m_alive && m_phase == _match.phase && m_round == _match.round;
}

void LocalPrediction::Step(const Simulation &_match, std::uint64_t _sequence, Detail::MoveIntent _input,
                           float _deltaTime)
{
    if (Matches(_match))
        m_movement.Step(_sequence, _input, _deltaTime, SimulateMovement(_match));
}

std::optional<Vec3> LocalPrediction::View(const Simulation &_match, Detail::MoveIntent _input, float _deltaTime)
{
    if (!Matches(_match))
        return std::nullopt;
    return m_movement.View(_input, _deltaTime, SimulateMovement(_match));
}
