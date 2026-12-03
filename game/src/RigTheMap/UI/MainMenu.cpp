#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/MainMenu.hpp>
#include <RigTheMap/Runtime.hpp>

using namespace Canis;

namespace RigTheMap
{
namespace
{
ScriptConf mainMenuConfig;
}

void MainMenu::PlayLocal(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->StartPractice(true);
}

void MainMenu::CreateGame(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        game->m_joining = false;
        game->OpenScreen(MenuScreen::Multiplayer);
    }
}

void MainMenu::JoinGame(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        game->m_joining = true;
        game->OpenScreen(MenuScreen::Multiplayer);
    }
}

void MainMenu::OpenSettings(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        game->m_settingsReturn = game->m_screen;
        game->OpenScreen(MenuScreen::Settings);
    }
}

void MainMenu::ChooseMap(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        if (game->CanConfigureLobby())
        {
            game->m_levelReturn = game->m_screen;
            game->OpenScreen(MenuScreen::LevelSelect);
        }
    }
}

void MainMenu::Quit(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->m_app.scene.QuitGame();
}

void RegisterMainMenuScript(App &_app)
{
    mainMenuConfig = {};
    DEFAULT_CONFIG(mainMenuConfig, MainMenu);
    RegisterUIAction(mainMenuConfig, "Play Local", &MainMenu::PlayLocal);
    RegisterUIAction(mainMenuConfig, "Create Game", &MainMenu::CreateGame);
    RegisterUIAction(mainMenuConfig, "Join Game", &MainMenu::JoinGame);
    RegisterUIAction(mainMenuConfig, "Open Settings", &MainMenu::OpenSettings);
    RegisterUIAction(mainMenuConfig, "Choose Map", &MainMenu::ChooseMap);
    RegisterUIAction(mainMenuConfig, "Quit", &MainMenu::Quit);
    mainMenuConfig.DEFAULT_DRAW_INSPECTOR(MainMenu);
    _app.RegisterScript(mainMenuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(mainMenuConfig, MainMenu)
} // namespace RigTheMap
