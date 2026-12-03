#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class WeaponDefinition : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::WeaponDefinition";
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle viewmodel;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle fireSound;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle reloadSound;
    CANIS_EDITOR_EXPORT float damage = 0;
    CANIS_EDITOR_EXPORT float fireInterval = 1;
    CANIS_EDITOR_EXPORT float range = 100;
    CANIS_EDITOR_EXPORT int magazineSize = 0;
    CANIS_EDITOR_EXPORT float reloadSeconds = 0;
};

void RegisterWeaponDefinitionScript(Canis::App &_app);
void UnRegisterWeaponDefinitionScript(Canis::App &_app);
} // namespace RigTheMap
