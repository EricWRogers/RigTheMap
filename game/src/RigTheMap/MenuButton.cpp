#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <Canis/Window.hpp>
#include <RigTheMap/MenuButton.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::MenuButton
template<> void Canis::EditorExports<RigTheMap::MenuButton>::Register(Canis::ScriptConf& menuButtonConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(menuButtonConfig, RigTheMap::MenuButton, action);
    REGISTER_PROPERTY(menuButtonConfig, RigTheMap::MenuButton, caption);
    REGISTER_PROPERTY(menuButtonConfig, RigTheMap::MenuButton, focus);
    REGISTER_PROPERTY(menuButtonConfig, RigTheMap::MenuButton, knob);
}
// CANIS EDITOR EXPORTS END RigTheMap::MenuButton
namespace RigTheMap
{
namespace
{
ScriptConf menuButtonConfig;
}

void MenuButton::Show(const MenuOption *_option, int _focusedAction)
{
    entity.SetActive(_option != nullptr);
    m_action = _option && _option->enabled ? _option->action : -1;
    auto &button = entity.GetComponent<UIButton>();
    button.active = m_action >= 0;
    if (focus)
        focus.SetActive(m_action >= 0 && m_action == _focusedAction);
    if (!_option)
    {
        button.activated = false;
        return;
    }
    if (caption)
        caption.GetComponent<Text>().SetText(_option->label);
    if (knob)
    {
        const float width = entity.GetComponent<RectLayout>().GetLogicalSize().x;
        auto &layout = knob.GetComponent<RectLayout>();
        layout.SetLocalPosition({width * Clamp01(_option->volume), 0});
    }
}

MenuSelection MenuButton::Consume()
{
    auto &button = entity.GetComponent<UIButton>();
    if (!button.activated)
        return {};
    button.activated = false;
    MenuSelection selection{m_action};
    if (knob && m_action >= 0)
    {
        const auto &rect = entity.GetComponent<RectLayout>();
        const auto matrix = rect.GetCanvasLocalMatrix();
        auto &window = entity.scene.GetWindow();
        const float centeredX = entity.scene.GetInputManager().mouse.x - window.GetScreenWidth() * .5f;
        // Menu sliders have no rotation and a left-aligned pivot.
        const float width = matrix[0].x * rect.GetLogicalSize().x;
        if (width > 0)
            selection.volume = Clamp01((centeredX - matrix[3].x) / width);
    }
    return selection;
}

void RegisterMenuButtonScript(App &_app)
{
    Canis::EditorExports<RigTheMap::MenuButton>::Register(menuButtonConfig);
    DEFAULT_CONFIG(menuButtonConfig, MenuButton);
    menuButtonConfig.DEFAULT_DRAW_INSPECTOR(MenuButton);
    _app.RegisterScript(menuButtonConfig);
}

DEFAULT_UNREGISTER_SCRIPT(menuButtonConfig, MenuButton)
} // namespace RigTheMap
