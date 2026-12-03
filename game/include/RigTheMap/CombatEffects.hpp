#pragma once
#include <Canis/AssetHandle.hpp>
#include <Canis/Math.hpp>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
namespace Canis
{
class Scene;
}
namespace RigTheMap
{
class CombatFeedback;
struct CombatEvent;
class CombatEffects
{
  public:
    static constexpr std::size_t bulletCapacity = 64, decalCapacity = 128;
    struct Stats
    {
        std::uint64_t shots = 0, impacts = 0;
        std::size_t activeBullets = 0, activeDecals = 0, ownedEntities = 0;
    };
    struct Sample
    {
        std::uint64_t serial = 0;
        Canis::Vector3 head{0}, tail{0};
        bool launched = false;
        int damage = 0;
    };
    CombatEffects(Canis::Scene &_scene, const CombatFeedback &_feedback);
    ~CombatEffects();
    CombatEffects(const CombatEffects &) = delete;
    CombatEffects &operator=(const CombatEffects &) = delete;
    void Reset();
    void Play(const CombatEvent &_event, Canis::Vector3 _muzzle, bool _showPlayerImpact);
    void Update(float _deltaTime);
    Stats GetStats() const;
    std::vector<Sample> Samples() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
} // namespace RigTheMap
