#pragma once
#include <Canis/Network.hpp>
#include <Canis/NetworkCommandQueue.hpp>
#include <Canis/NetworkStateStream.hpp>
#include <Simulation.hpp>
#include <Multiplayer/LocalPrediction.hpp>
#include <Player/PlayerMotion.hpp>
#include <set>
namespace Wire = Canis::NetworkStateStream;
std::string FormatInput(const Detail::MoveIntent &_input);

class NetworkGame
{
  public:
    static constexpr int snapshotRate = 60;

    explicit NetworkGame(Canis::NetworkSession &_session) : net(_session)
    {
    }
    Canis::NetworkSession &net;
    Simulation state;
    unsigned rejected = 0, deliveryFailures = 0;
    void Update(float _dt);
    void Send(const std::string &_action, const std::string &_payload = "");
    void Reset();
    std::uint64_t PlacementGeneration() const
    {
        return net.IsClient() ? m_receivedPlacements.epoch : m_placementEpoch;
    }
    PlayerMotion &Motion() { return m_motion; }
    void StageInput(Detail::MoveIntent _input);
    std::optional<Vec3> PredictedFeet(float _deltaTime);
    std::optional<Vec3> LatestCameraFeet() const;

  private:
    Canis::NetworkCommandQueue m_commands;
    uint64_t m_inputSequence = 0, m_revision = 0, m_received = 0;
    double m_accumulator = 0;
    float m_assemblyAge = 0;
    double m_nextSnapshotTick = 0;
    Phase m_snapshotPhase = Phase::Lobby;
    int m_snapshotRound = 0;
    std::uint64_t m_placementEpoch = 1;
    std::size_t m_placementCount = 0;
    std::map<std::uint32_t, std::size_t> m_placementAcks;
    PlacementSnapshot m_receivedPlacements;
    double m_nextPlacementAckTick = 0;
    std::uint64_t m_motionRevision = 0;
    double m_lastMotionTick = 0, m_lastSnapshotTick = 0;
    Wire::Assembly m_motionAssembly;
    double m_tick = 0;
    PlayerMotion m_motion;
    Wire::Assembly m_assembly;
    std::map<uint32_t, uint64_t> m_sequences, m_inputs;
    std::map<uint32_t, float> m_inputAge;
    Canis::NetworkInputBuffer<Detail::MoveIntent> m_inputBuffer;
    LocalPrediction m_prediction;
    std::uint64_t m_confirmedRevision = 0;
    double m_confirmedTick = 0;

    void Tick(float _deltaTime, std::uint32_t _local);
    void UpdateCommands(float _deltaTime, std::uint32_t _local);
    void UpdateHost(float _deltaTime, std::uint32_t _local);
    std::set<std::uint32_t> UpdateRoster();
    void ApplyCommands(const std::set<std::uint32_t> &_connected, std::uint32_t _local);
    void ExpireInputs(float _deltaTime);
    void PublishSnapshots(const std::set<std::uint32_t> &_connected, std::uint32_t _local);
    void UpdateGuest(float _deltaTime, std::uint32_t _local);
    void AcknowledgePlacements(std::uint32_t _sender, const std::string &_payload);
    void UpdatePrediction(std::uint32_t _local, float _deltaTime);
    bool PredictionReady() const;
    bool HasNewerMovement(std::uint32_t _local) const;
};
