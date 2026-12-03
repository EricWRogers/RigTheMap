#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Construction/ConstructionTool.hpp>
#include <RigTheMap/Simulation.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::ConstructionTool
template<> void Canis::EditorExports<RigTheMap::ConstructionTool>::Register(Canis::ScriptConf& constructionToolConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(constructionToolConfig, RigTheMap::ConstructionTool, noticeSeconds);
}
// CANIS EDITOR EXPORTS END RigTheMap::ConstructionTool
namespace RigTheMap
{
namespace
{
ScriptConf constructionToolConfig;
}

const char *ConstructionTool::PlacementProblem(const Simulation &_match, const Player &_player,
                                               Vector2 _aim) const
{
    if (_player.builds <= 0)
        return "No placements left this round";
    if (_player.weapon.cooldown > 0)
        return "Placement recharging";
    Player preview = _player;
    preview.input.yaw = _aim.x;
    preview.input.pitch = _aim.y;
    return _match.PreviewPlacement(preview) ? "" : "Aim at a surface to place";
}

void RegisterConstructionToolScript(App &_app)
{
    Canis::EditorExports<RigTheMap::ConstructionTool>::Register(constructionToolConfig);
    DEFAULT_CONFIG(constructionToolConfig, ConstructionTool);
    constructionToolConfig.DEFAULT_DRAW_INSPECTOR(ConstructionTool);
    _app.RegisterScript(constructionToolConfig);
}
DEFAULT_UNREGISTER_SCRIPT(constructionToolConfig, ConstructionTool)
} // namespace RigTheMap
