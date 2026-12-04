#include <Canis/ConfigHelper.hpp>
#include <UI/ConnectionMenu.hpp>
#include <Runtime.hpp>

using namespace Canis;

namespace
{
ScriptConf connectionMenuConfig;
}

void ConnectionMenu::CreateLanLobby(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChooseConnectionMode(0);
}

void ConnectionMenu::JoinByAddress(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChooseConnectionMode(1);
}

void ConnectionMenu::CreateRelayLobby(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChooseConnectionMode(2);
}

void ConnectionMenu::JoinWithCode(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->ChooseConnectionMode(3);
}

void ConnectionMenu::Connect(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->Connect(game->m_connectionMode);
}

void ConnectionMenu::BackToConnectionModes(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        if (game->m_networkSession)
            game->LeaveSession(MenuScreen::Multiplayer);
        else
            game->OpenScreen(MenuScreen::Multiplayer);
    }
}

void ConnectionMenu::BackToMainMenu(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
        game->OpenScreen(MenuScreen::MainMenu);
}

void RegisterConnectionMenuScript(App &_app)
{
    connectionMenuConfig = {};
    DEFAULT_CONFIG(connectionMenuConfig, ConnectionMenu);
    RegisterUIAction(connectionMenuConfig, "Create Lan Lobby", &ConnectionMenu::CreateLanLobby);
    RegisterUIAction(connectionMenuConfig, "Join By Address", &ConnectionMenu::JoinByAddress);
    RegisterUIAction(connectionMenuConfig, "Create Relay Lobby", &ConnectionMenu::CreateRelayLobby);
    RegisterUIAction(connectionMenuConfig, "Join With Code", &ConnectionMenu::JoinWithCode);
    RegisterUIAction(connectionMenuConfig, "Connect", &ConnectionMenu::Connect);
    RegisterUIAction(connectionMenuConfig, "Back To Connection Modes", &ConnectionMenu::BackToConnectionModes);
    RegisterUIAction(connectionMenuConfig, "Back To Main Menu", &ConnectionMenu::BackToMainMenu);
    connectionMenuConfig.DEFAULT_DRAW_INSPECTOR(ConnectionMenu);
    _app.RegisterScript(connectionMenuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(connectionMenuConfig, ConnectionMenu)
