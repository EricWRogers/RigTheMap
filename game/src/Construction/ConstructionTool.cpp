#include <Canis/ConfigHelper.hpp>
#include <Construction/ConstructionTool.hpp>
#include <Simulation.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN ConstructionTool
template<> void Canis::EditorExports<ConstructionTool>::Register(Canis::ScriptConf& constructionToolConfig)
{
    REGISTER_PROPERTY(constructionToolConfig, ConstructionTool, noticeSeconds);
}
// CANIS EDITOR EXPORTS END ConstructionTool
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
    Canis::EditorExports<ConstructionTool>::Register(constructionToolConfig);
    DEFAULT_CONFIG(constructionToolConfig, ConstructionTool);
    constructionToolConfig.DEFAULT_DRAW_INSPECTOR(ConstructionTool);
    _app.RegisterScript(constructionToolConfig);
}
DEFAULT_UNREGISTER_SCRIPT(constructionToolConfig, ConstructionTool)
