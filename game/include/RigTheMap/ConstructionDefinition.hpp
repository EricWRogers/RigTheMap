#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class ConstructionDefinition : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::ConstructionDefinition";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle prefab;
    CANIS_EDITOR_EXPORT Canis::Vector3 halfSize{1};
    CANIS_EDITOR_EXPORT Canis::Vector3 center{0};
    CANIS_EDITOR_EXPORT bool rotatesToSurface = false;
    CANIS_EDITOR_EXPORT bool solid = true;
};

void RegisterConstructionDefinitionScript(Canis::App &_app);
void UnRegisterConstructionDefinitionScript(Canis::App &_app);
} // namespace RigTheMap
