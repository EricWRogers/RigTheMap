#include <Canis/ConfigHelper.hpp>
#include <Construction/ConstructionTool.hpp>
#include <Construction/ConstructionRules.hpp>
#include <Player/PlayerController.hpp>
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

void ConstructionTool::Update(float _deltaTime)
{
    m_noticeTime = Max(0.f, m_noticeTime - Clamp(_deltaTime, 0.f, .1f));
    if (m_noticeTime == 0)
        m_notice.clear();
}

void ConstructionTool::ReadInput(const PlayerInput &_input, const Simulation &_match, const Player &_player,
                                 Vector2 _aim)
{
    if (_input.selection != 0)
        scrollRequested.Emit(_input.selection);
    rotationRequested.Emit(_input.rotation);

    if (!_input.place)
        return;

    m_notice = PlacementProblem(_match, _player, _aim);
    m_noticeTime = noticeSeconds;
    if (m_notice.empty())
        placementRequested.Emit();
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
    return ConstructionRules::Preview(_match, preview) ? "" : "Aim at a surface to place";
}

void RegisterConstructionToolScript(App &_app)
{
    Canis::EditorExports<ConstructionTool>::Register(constructionToolConfig);
    DEFAULT_CONFIG(constructionToolConfig, ConstructionTool);
    constructionToolConfig.DEFAULT_DRAW_INSPECTOR(ConstructionTool);
    _app.RegisterScript(constructionToolConfig);
}
DEFAULT_UNREGISTER_SCRIPT(constructionToolConfig, ConstructionTool)
