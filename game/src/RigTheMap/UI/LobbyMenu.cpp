#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/LobbyMenu.hpp>
#include <RigTheMap/Runtime.hpp>

using namespace Canis;

namespace RigTheMap
{
namespace
{
ScriptConf lobbyMenuConfig;
}

void LobbyMenu::ToggleReady(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ToggleReady(game->m_game.net.GetLocalClientId());
}

void LobbyMenu::StartMatch(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        if (game->m_game.net.IsHost())
            game->Send("start");
    }
}

void LobbyMenu::SwitchTeam(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        const auto id = game->m_game.net.GetLocalClientId();
        const auto player = game->m_game.state.players.find(id);
        if (player != game->m_game.state.players.end())
            game->Send("team", std::to_string(1 - player->second.team));
    }
}

void LobbyMenu::Leave(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->LeaveSession();
}

void LobbyMenu::PreviousPlayers(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        --game->m_lobbyPage;
}

void LobbyMenu::MorePlayers(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        ++game->m_lobbyPage;
}

void RegisterLobbyMenuScript(App &_app)
{
    lobbyMenuConfig = {};
    DEFAULT_CONFIG(lobbyMenuConfig, LobbyMenu);
    RegisterUIAction(lobbyMenuConfig, "Toggle Ready", &LobbyMenu::ToggleReady);
    RegisterUIAction(lobbyMenuConfig, "Start Match", &LobbyMenu::StartMatch);
    RegisterUIAction(lobbyMenuConfig, "Switch Team", &LobbyMenu::SwitchTeam);
    RegisterUIAction(lobbyMenuConfig, "Leave", &LobbyMenu::Leave);
    RegisterUIAction(lobbyMenuConfig, "Previous Players", &LobbyMenu::PreviousPlayers);
    RegisterUIAction(lobbyMenuConfig, "More Players", &LobbyMenu::MorePlayers);
    lobbyMenuConfig.DEFAULT_DRAW_INSPECTOR(LobbyMenu);
    _app.RegisterScript(lobbyMenuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(lobbyMenuConfig, LobbyMenu)
} // namespace RigTheMap
