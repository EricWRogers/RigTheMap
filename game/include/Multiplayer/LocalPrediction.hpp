#pragma once

#include <Player/PlayerMotion.hpp>
#include <Rounds.hpp>
#include <Canis/NetworkCharacterMovement.hpp>
#include <optional>

class Simulation;

class LocalPrediction
{
  public:
    void Confirm(const Simulation &_match, const Player &_player, std::uint64_t _acknowledged);
    void Step(const Simulation &_match, std::uint64_t _sequence, Detail::MoveIntent _input, float _deltaTime);
    std::optional<Vec3> View(const Simulation &_match, Detail::MoveIntent _input, float _deltaTime);

  private:
    bool Matches(const Simulation &_match) const;

    Canis::NetworkCharacterMovement<Player, Detail::MoveIntent> m_movement;
    std::uint32_t m_playerId = 0;
    int m_deaths = 0;
    Phase m_phase = Phase::Lobby;
    int m_round = 0;
    bool m_alive = false;
};
