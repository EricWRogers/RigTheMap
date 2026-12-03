#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/TeamSpawn.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::TeamSpawn
template<> void Canis::EditorExports<RigTheMap::TeamSpawn>::Register(Canis::ScriptConf& teamSpawnConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(teamSpawnConfig, RigTheMap::TeamSpawn, team);
    REGISTER_PROPERTY(teamSpawnConfig, RigTheMap::TeamSpawn, lane);
}
// CANIS EDITOR EXPORTS END RigTheMap::TeamSpawn
namespace RigTheMap
{
namespace
{
ScriptConf teamSpawnConfig;
}

void RegisterTeamSpawnScript(App &_app)
{
    Canis::EditorExports<RigTheMap::TeamSpawn>::Register(teamSpawnConfig);
    DEFAULT_CONFIG(teamSpawnConfig, TeamSpawn);
    teamSpawnConfig.DEFAULT_DRAW_INSPECTOR(TeamSpawn);
    _app.RegisterScript(teamSpawnConfig);
}

DEFAULT_UNREGISTER_SCRIPT(teamSpawnConfig, TeamSpawn)
} // namespace RigTheMap
