#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/MenuButton.hpp>
#include <RigTheMap/MenuPage.hpp>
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
    std::size_t next = 0;
    for (auto entity : buttons)
    {
        auto *button = entity.GetScript<MenuButton>();
        if (!button)
            continue;
        const MenuOption *option = nullptr;
        if (button->action < 0)
        {
            if (next < _frame.options.size())
                option = &_frame.options[next++];
        }
        else
        {
            const auto row = std::ranges::find(_frame.options, button->action, &MenuOption::action);
            if (row != _frame.options.end())
                option = &*row;
        }
        button->Show(option, _frame.focusedAction);
    }
}

MenuSelection MenuPage::Consume()
{
    for (auto entity : buttons)
        if (auto *button = entity.GetScript<MenuButton>())
        {
            const auto selection = button->Consume();
            if (selection.action >= 0)
                return selection;
        }
    return {};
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
