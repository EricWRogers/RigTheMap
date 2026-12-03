#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

class MapChoice : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "MapChoice";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle map;

    void SelectMap(const Canis::UIActionContext &_context);
};

void RegisterMapChoiceScript(Canis::App &_app);
void UnRegisterMapChoiceScript(Canis::App &_app);
