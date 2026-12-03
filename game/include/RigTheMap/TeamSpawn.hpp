#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class TeamSpawn : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::TeamSpawn";
    CANIS_EDITOR_EXPORT int team = 0;
    CANIS_EDITOR_EXPORT int lane = 0;
};

void RegisterTeamSpawnScript(Canis::App &_app);
void UnRegisterTeamSpawnScript(Canis::App &_app);
} // namespace RigTheMap
