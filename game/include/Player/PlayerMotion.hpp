#pragma once

#include <Player/Player.hpp>
#include <Rounds.hpp>
#include <Canis/NetworkCharacterMovement.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class Simulation;

struct PlayerPose
{
    Vec3 position{0};
    Detail::MoveIntent input;
    bool grounded = true;
};

class PlayerMotion
{
  public:
    static constexpr int tickRate = 120;

    void Record(const Simulation &_match, double _tick);
    static std::string Snapshot(const Simulation &_match);
    bool Restore(std::string_view _snapshot, double _tick);
    void Advance(float _deltaTime);
    PlayerPose Sample(const Player &_player, Phase _phase, int _round) const;
    bool MatchesLatest(const Player &_player, Phase _phase, int _round) const;
    bool CanMove(std::uint32_t _id) const;
    std::optional<Vec3> LatestFeet(std::uint32_t _id) const;

  private:
    struct SampledPlayer
    {
        std::uint32_t id;
        PlayerPose pose;
        int team, deaths;
        bool alive;
    };
    struct Frame
    {
        double tick;
        std::vector<SampledPlayer> players;
    };

    static Frame Capture(const Simulation &_match, double _tick);
    void Append(Frame _frame, Phase _phase, int _round);
    static const SampledPlayer *Find(const Frame &_frame, std::uint32_t _id);
    Canis::NetworkMovementHistory<Frame, tickRate, 2> m_history;
    Phase m_phase = Phase::Lobby;
    int m_round = 0;
};
