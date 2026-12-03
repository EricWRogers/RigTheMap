#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/PauseMenu.hpp>
#include <RigTheMap/Runtime.hpp>

using namespace Canis;

namespace RigTheMap
{
namespace
{
ScriptConf pauseMenuConfig;
}

void PauseMenu::Resume(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->OpenScreen(MenuScreen::Gameplay);
}

void PauseMenu::RestartPractice(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        if (game->m_practice)
            game->StartPractice(true);
    }
}

void PauseMenu::ReturnToLobby(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        if (game->m_game.net.IsHost())
            game->Send("return");
    }
}

void PauseMenu::LeaveMatch(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->LeaveSession();
}

void PauseMenu::BackFromMapSelection(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->OpenScreen(game->m_levelReturn);
}

void RegisterPauseMenuScript(App &_app)
{
    pauseMenuConfig = {};
    DEFAULT_CONFIG(pauseMenuConfig, PauseMenu);
    RegisterUIAction(pauseMenuConfig, "Resume", &PauseMenu::Resume);
    RegisterUIAction(pauseMenuConfig, "Restart Practice", &PauseMenu::RestartPractice);
    RegisterUIAction(pauseMenuConfig, "Return To Lobby", &PauseMenu::ReturnToLobby);
    RegisterUIAction(pauseMenuConfig, "Leave Match", &PauseMenu::LeaveMatch);
    RegisterUIAction(pauseMenuConfig, "Back From Map Selection", &PauseMenu::BackFromMapSelection);
    pauseMenuConfig.DEFAULT_DRAW_INSPECTOR(PauseMenu);
    _app.RegisterScript(pauseMenuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(pauseMenuConfig, PauseMenu)
} // namespace RigTheMap
