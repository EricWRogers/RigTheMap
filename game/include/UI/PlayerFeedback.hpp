#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <cstdint>

namespace Canis
{
class App;
}

struct Player;
namespace Canis { struct LocalPlayer; }

class PlayerFeedback : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "PlayerFeedback";

    CANIS_EDITOR_EXPORT Canis::Entity damageOverlay = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity sharkOverlay = nullptr;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle hurtSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle deathSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle respawnSound;
    CANIS_EDITOR_EXPORT float flashSeconds = .35f;
    CANIS_EDITOR_EXPORT void OnHurt();
    CANIS_EDITOR_EXPORT void OnDeath();

    void OnLocalPlayerReady(const Canis::LocalPlayer &_player);
    void OnLocalPlayerLost(const Canis::LocalPlayer &_player);
    void Show(const Player *_player, bool _visible);

  private:
    bool m_bindHealth = true;
    void SyncHealth(const Player &_player);
};

void RegisterPlayerFeedbackScript(Canis::App &_app);
void UnRegisterPlayerFeedbackScript(Canis::App &_app);
