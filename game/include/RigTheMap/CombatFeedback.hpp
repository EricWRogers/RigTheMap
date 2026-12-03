#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Signal.hpp>
#include <RigTheMap/CombatEffects.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class Simulation;
class WeaponController;
class WorldActors;
struct CombatEvent;
struct MatchAssets;
struct Player;

class CombatFeedback : public Canis::ScriptableEntity
{
  public:
    explicit CombatFeedback(Canis::Entity &_entity);
    static constexpr const char *ScriptName = "RigTheMap::CombatFeedback";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle muzzle;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle tracer;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle decal;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle surfaceImpact;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle playerImpact;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle impactSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle sharkImpactSound;
    Canis::Signal<bool> hitConfirmed;

    void Destroy() override;
    void Show(const Simulation &_match, const MatchAssets &_assets, const Player *_localPlayer,
              WorldActors &_actors, WeaponController &_weapon, float _deltaTime);

  private:
    CombatEffects m_effects;
    std::uint64_t m_lastSerial = 0;

    void TraceEffects() const;
};

void RegisterCombatFeedbackScript(Canis::App &_app);
void UnRegisterCombatFeedbackScript(Canis::App &_app);
} // namespace RigTheMap
