#include <Canis/ConfigHelper.hpp>
#include <TeamSpawn.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN TeamSpawn
template<> void Canis::EditorExports<TeamSpawn>::Register(Canis::ScriptConf& teamSpawnConfig)
{
    REGISTER_PROPERTY(teamSpawnConfig, TeamSpawn, team);
    REGISTER_PROPERTY(teamSpawnConfig, TeamSpawn, lane);
}
// CANIS EDITOR EXPORTS END TeamSpawn
namespace
{
ScriptConf teamSpawnConfig;
}

void RegisterTeamSpawnScript(App &_app)
{
    Canis::EditorExports<TeamSpawn>::Register(teamSpawnConfig);
    DEFAULT_CONFIG(teamSpawnConfig, TeamSpawn);
    teamSpawnConfig.DEFAULT_DRAW_INSPECTOR(TeamSpawn);
    _app.RegisterScript(teamSpawnConfig);
}

DEFAULT_UNREGISTER_SCRIPT(teamSpawnConfig, TeamSpawn)
