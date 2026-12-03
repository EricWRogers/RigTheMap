#pragma once

#include <RigTheMap/Player/Player.hpp>
#include <RigTheMap/Rounds.hpp>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace RigTheMap
{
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
    static constexpr float tickRate = 60.f;

    void Record(const Simulation &_match, double _tick);
    static std::string Snapshot(const Simulation &_match);
    bool Restore(std::string_view _snapshot, double _tick);
    void Advance(float _deltaTime);
    PlayerPose Sample(const Player &_player, Phase _phase, int _round, bool _local) const;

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
    std::deque<Frame> m_frames;
    double m_renderTick = 0;
    Phase m_phase = Phase::Lobby;
    int m_round = 0;
};
} // namespace RigTheMap
