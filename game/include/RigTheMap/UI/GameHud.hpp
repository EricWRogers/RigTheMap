#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <SuperPupUtilities/Helper/Health.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
struct Player;
class Simulation;

class GameHud : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::GameHud";
    CANIS_EDITOR_EXPORT Canis::Entity healthFill = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity healthLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity livesLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity ammoPanel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity ammoFill = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity ammoLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity weaponLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity reloadLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity buildLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity roundLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity noticeLabel = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity reticle = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity hitMarker = nullptr;
    CANIS_EDITOR_EXPORT Canis::TextureAssetHandle defaultReticle;
    CANIS_EDITOR_EXPORT Canis::TextureAssetHandle sharkReticle;
    CANIS_EDITOR_EXPORT Canis::TextureAssetHandle shotgunReticle;
    CANIS_EDITOR_EXPORT Canis::TextureAssetHandle reloadReticle;

    void Ready() override;
    void Update(float _deltaTime) override;
    void Show(const Simulation &_match, const Player *_player, const std::string &_notice, bool _visible);
    void ConfirmHit(const bool &_elimination);
    CANIS_EDITOR_EXPORT void OnHealthChanged(const SuperPupUtilities::Helper::HealthChangedObject &_change);

  private:
    void SetFill(Canis::Entity _fill, float _width, float _fraction, Canis::Color _color);
    float m_healthWidth = 0;
    float m_ammoWidth = 0;
    float m_hitTime = 0;
    Canis::TextureAssetHandle m_reticle;
};

void RegisterGameHudScript(Canis::App &_app);
void UnRegisterGameHudScript(Canis::App &_app);
} // namespace RigTheMap
