#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

namespace RigTheMap
{
class MapChoice : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MapChoice";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle map;

    void SelectMap(const Canis::UIActionContext &_context);
};

void RegisterMapChoiceScript(Canis::App &_app);
void UnRegisterMapChoiceScript(Canis::App &_app);
} // namespace RigTheMap
