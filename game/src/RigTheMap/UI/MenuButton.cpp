#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/MenuButton.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::MenuButton
template<> void Canis::EditorExports<RigTheMap::MenuButton>::Register(Canis::ScriptConf& menuButtonConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(menuButtonConfig, RigTheMap::MenuButton, row);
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

void MenuButton::Show(const MenuOption *_option, std::string_view _focusedRow)
{
    entity.SetActive(_option != nullptr);
    const bool active = _option && _option->enabled;
    if (auto *button = entity.TryGetComponent<UIButton>())
    {
        button->active = active;
        if (!_option)
            button->activated = false;
    }
    if (auto *field = entity.TryGetComponent<UIInputField>())
        field->active = active;
    if (focus)
        focus.SetActive(active && row == _focusedRow);
    if (!_option)
        return;
    if (caption)
        caption.GetComponent<Text>().SetText(_option->label);
    if (knob)
    {
        const float width = entity.GetComponent<RectLayout>().GetLogicalSize().x;
        auto &layout = knob.GetComponent<RectLayout>();
        layout.SetLocalPosition({width * Clamp01(_option->volume), 0});
    }
}

float MenuButton::VolumeAt(Vector2 _pointerPosition) const
{
    if (!knob)
        return -1.f;
    const auto &rect = entity.GetComponent<RectLayout>();
    const auto matrix = rect.GetCanvasLocalMatrix();
    // Sliders use a left-aligned pivot and an unrotated horizontal track.
    const float width = matrix[0].x * rect.GetLogicalSize().x;
    return width > 0 ? Clamp01((_pointerPosition.x - matrix[3].x) / width) : -1.f;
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
