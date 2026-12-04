#pragma once
#include <Canis/Network.hpp>
#include <Simulation.hpp>
#include <Multiplayer/LocalPrediction.hpp>
#include <Player/PlayerMotion.hpp>
#include <deque>
// Application fragmentation stays below the legacy relay datagram limit and never
// exposes serialized punctuation to NetworkSession's SanitizeToken.
namespace Wire
{
constexpr size_t maxBytes = 65536, chunkBytes = 480;
constexpr size_t maxChunks = (maxBytes + chunkBytes - 1) / chunkBytes;
std::vector<std::string> Pack(uint64_t _revision, const std::string &_data);
struct Assembly
{
    uint64_t pending = 0, checksum = 0;
    size_t bytes = 0, count = 0;
    std::vector<std::string> chunks;
    bool Accept(const std::string &_packet, uint64_t &_revision, std::string &_complete);
};
} // namespace Wire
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
    PlayerMotion &Motion() { return m_motion; }
    void StageInput(Detail::MoveIntent _input);
    std::optional<Vec3> PredictedFeet(float _deltaTime);
    std::optional<Vec3> LatestCameraFeet() const;

  private:
    struct Pending
    {
        uint64_t sequence;
        std::string command, payload;
        float age = 0, retry = 0;
    };
    std::deque<Pending> m_pending;
    uint64_t m_outgoing = 0, m_inputSequence = 0, m_revision = 0, m_received = 0;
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
    Detail::MoveIntent m_stagedInput;
    bool m_hasStagedInput = false, m_jumpPending = false, m_firePending = false;
    LocalPrediction m_prediction;
    std::uint64_t m_confirmedRevision = 0;
    double m_confirmedTick = 0;

    void Tick(float _deltaTime, std::uint32_t _local);
    void AcknowledgePlacements(std::uint32_t _sender, const std::string &_payload);
    void UpdatePrediction(std::uint32_t _local, float _deltaTime);
    bool PredictionReady() const;
    bool HasNewerMovement(std::uint32_t _local) const;
};
