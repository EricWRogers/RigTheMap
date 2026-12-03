#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <cstdint>

namespace Canis
{
class App;
}

namespace RigTheMap
{
struct Player;

class PlayerFeedback : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::PlayerFeedback";

    CANIS_EDITOR_EXPORT Canis::Entity damageOverlay = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity sharkOverlay = nullptr;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle hurtSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle deathSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle respawnSound;
    CANIS_EDITOR_EXPORT float flashSeconds = .35f;
    CANIS_EDITOR_EXPORT void OnHurt();
    CANIS_EDITOR_EXPORT void OnDeath();

    void Show(const Player *_player, bool _visible);

  private:
    std::uint32_t m_observedPlayer = 0;
    void SyncHealth(const Player &_player);
};

void RegisterPlayerFeedbackScript(Canis::App &_app);
void UnRegisterPlayerFeedbackScript(Canis::App &_app);
} // namespace RigTheMap
