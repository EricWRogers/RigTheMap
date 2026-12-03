#pragma once

#include <RigTheMap/Player/Player.hpp>
#include <RigTheMap/Rounds.hpp>
#include <deque>
#include <optional>

namespace RigTheMap
{
class Simulation;

class LocalPrediction
{
  public:
    void Confirm(const Simulation &_match, const Player &_player, std::uint64_t _acknowledged);
    void Step(const Simulation &_match, std::uint64_t _sequence, Detail::MoveIntent _input, float _deltaTime);
    std::optional<Vec3> View(const Simulation &_match, Detail::MoveIntent _input, float _deltaTime);

  private:
    struct Command
    {
        std::uint64_t sequence;
        Detail::MoveIntent input;
        float deltaTime;
    };

    void Apply(const Simulation &_match, const Command &_command);

    std::deque<Command> m_pending;
    Player m_player;
    Phase m_phase = Phase::Lobby;
    int m_round = 0;
    Vec3 m_correction{0};
    float m_renderRemainder = 0;
    float m_step = 1.f / 60.f;
};
} // namespace RigTheMap
