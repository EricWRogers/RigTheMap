#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/SettingsMenu.hpp>
#include <RigTheMap/Runtime.hpp>

using namespace Canis;

namespace RigTheMap
{
namespace
{
ScriptConf settingsMenuConfig;
}

void SettingsMenu::MasterVolume(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->AdjustMenuVolume(0, _context);
}

void SettingsMenu::MusicVolume(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->AdjustMenuVolume(1, _context);
}

void SettingsMenu::EffectsVolume(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->AdjustMenuVolume(2, _context);
}

void SettingsMenu::FewerLives(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChangeMatchSetting(true, -1);
}

void SettingsMenu::MoreLives(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChangeMatchSetting(true, 1);
}

void SettingsMenu::FewerPlacements(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChangeMatchSetting(false, -1);
}

void SettingsMenu::MorePlacements(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChangeMatchSetting(false, 1);
}

void SettingsMenu::ToggleRifle(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->TogglePrimaryWeapon(0);
}

void SettingsMenu::ToggleSharkLauncher(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->TogglePrimaryWeapon(1);
}

void SettingsMenu::ToggleHammer(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->TogglePrimaryWeapon(2);
}

void SettingsMenu::ToggleShotgun(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->TogglePrimaryWeapon(3);
}

void SettingsMenu::Back(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->OpenScreen(game->m_settingsReturn);
}

void RegisterSettingsMenuScript(App &_app)
{
    settingsMenuConfig = {};
    DEFAULT_CONFIG(settingsMenuConfig, SettingsMenu);
    RegisterUIAction(settingsMenuConfig, "Master Volume", &SettingsMenu::MasterVolume);
    RegisterUIAction(settingsMenuConfig, "Music Volume", &SettingsMenu::MusicVolume);
    RegisterUIAction(settingsMenuConfig, "Effects Volume", &SettingsMenu::EffectsVolume);
    RegisterUIAction(settingsMenuConfig, "Fewer Lives", &SettingsMenu::FewerLives);
    RegisterUIAction(settingsMenuConfig, "More Lives", &SettingsMenu::MoreLives);
    RegisterUIAction(settingsMenuConfig, "Fewer Placements", &SettingsMenu::FewerPlacements);
    RegisterUIAction(settingsMenuConfig, "More Placements", &SettingsMenu::MorePlacements);
    RegisterUIAction(settingsMenuConfig, "Toggle Rifle", &SettingsMenu::ToggleRifle);
    RegisterUIAction(settingsMenuConfig, "Toggle Shark Launcher", &SettingsMenu::ToggleSharkLauncher);
    RegisterUIAction(settingsMenuConfig, "Toggle Hammer", &SettingsMenu::ToggleHammer);
    RegisterUIAction(settingsMenuConfig, "Toggle Shotgun", &SettingsMenu::ToggleShotgun);
    RegisterUIAction(settingsMenuConfig, "Back", &SettingsMenu::Back);
    settingsMenuConfig.DEFAULT_DRAW_INSPECTOR(SettingsMenu);
    _app.RegisterScript(settingsMenuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(settingsMenuConfig, SettingsMenu)
} // namespace RigTheMap
