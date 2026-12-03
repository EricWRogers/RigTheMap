#include <Canis/ConfigHelper.hpp>
#include <Canis/ECS/Systems/UIInteractionSystem.hpp>
#include <RigTheMap/UI/MenuButton.hpp>
#include <RigTheMap/UI/MenuPage.hpp>
#include <algorithm>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::MenuPage
template<> void Canis::EditorExports<RigTheMap::MenuPage>::Register(Canis::ScriptConf& menuPageConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(menuPageConfig, RigTheMap::MenuPage, title);
    REGISTER_PROPERTY(menuPageConfig, RigTheMap::MenuPage, status);
    REGISTER_PROPERTY(menuPageConfig, RigTheMap::MenuPage, detail);
    REGISTER_PROPERTY(menuPageConfig, RigTheMap::MenuPage, buttons);
}
// CANIS EDITOR EXPORTS END RigTheMap::MenuPage
namespace RigTheMap
{
namespace
{
ScriptConf menuPageConfig;

void SetCaption(Entity _label, const std::string &_text)
{
    if (auto *label = _label.TryGetComponent<Text>())
        label->SetText(_text);
}
}

void MenuPage::Show(const MenuFrame &_frame)
{
    SetCaption(title, _frame.title);
    SetCaption(status, _frame.status);
    SetCaption(detail, _frame.detail);
    for (auto entity : buttons)
        if (auto *button = entity.GetScript<MenuButton>())
        {
            const auto option = std::ranges::find(_frame.options, button->row, &MenuOption::row);
            button->Show(option != _frame.options.end() ? &*option : nullptr, _frame.focusedRow);
        }
}

void MenuPage::Activate(std::string_view _row, std::string_view _direction)
{
    for (auto source : buttons)
    {
        const auto *view = source.GetScript<MenuButton>();
        if (!view || view->row != _row || !source.IsActive())
            continue;
        if (const auto *field = source.TryGetComponent<UIInputField>())
        {
            if (field->active && _direction.empty())
                if (auto *ui = source.scene.GetSystem<UIInteractionSystem>())
                    ui->FocusInputField(source.TryGet());
            return;
        }
        auto *button = source.TryGetComponent<UIButton>();
        if (!button || !button->active || (!_direction.empty() && !view->knob))
            continue;
        auto target = button->targetEntity ? button->targetEntity : source;
        if (target)
        {
            UIActionContext context;
            context.sourceEntity = source;
            context.targetEntity = target;
            context.payloadType = "keyboard";
            context.payloadValue = _direction;
            entity.scene.app->DispatchUIAction(*target.TryGet(), button->targetScript, button->actionName, context);
        }
        return;
    }
}

void RegisterMenuPageScript(App &_app)
{
    Canis::EditorExports<RigTheMap::MenuPage>::Register(menuPageConfig);
    DEFAULT_CONFIG(menuPageConfig, MenuPage);
    menuPageConfig.DEFAULT_DRAW_INSPECTOR(MenuPage);
    _app.RegisterScript(menuPageConfig);
}

DEFAULT_UNREGISTER_SCRIPT(menuPageConfig, MenuPage)
} // namespace RigTheMap
