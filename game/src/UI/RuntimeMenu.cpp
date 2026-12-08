#include <Canis/AssetManager.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/Canis.hpp>
#include <Canis/ECS/Systems/UIInteractionSystem.hpp>
#include <Canis/InputManager.hpp>
#include <Canis/PlayerPrefs.hpp>
#include <InputActions.generated.hpp>
#include <Maps.hpp>
#include <UI/MenuButton.hpp>
#include <Runtime.hpp>
#include <algorithm>
#include <cstdlib>

using namespace Canis;

const char *Runtime::ScreenName() const
{
    switch (m_screen)
    {
    case Screen::MainMenu:
        return "MainMenu";
    case Screen::Multiplayer:
        return "Multiplayer";
    case Screen::Connect:
        return "Connect";
    case Screen::Lobby:
        return "Lobby";
    case Screen::Pause:
        return "Pause";
    case Screen::Results:
        return "Results";
    case Screen::Settings:
        return "Settings";
    case Screen::LevelSelect:
        return "LevelSelect";
    default:
        return "Gameplay";
    }
}
void Runtime::OpenScreen(Screen _next)
{
    SaveConnectionFields();
    ClearInputFocus();
    m_screen = _next;
    m_focusedRow = _next == Screen::LevelSelect ? m_selectedMap : 0;
    m_menu = _next != Screen::Gameplay;
    m_visibleRows.clear();
    if (_next == Screen::MainMenu)
    {
        const auto path =
            AssetManager::ResolvePath(m_assets.mainMenu);
        if (m_loadedPath != path || m_app.scene.GetPath() != path)
        {
            m_loadedPath = path;
            m_created = false;
            m_app.LoadScene(m_loadedPath);
        }
    }
}
void Runtime::LeaveSession(Screen _next)
{
    m_game.net.Disconnect();
    m_game.Reset();
    ApplyTuning(m_game.state);
    m_practice = false;
    m_lobbyPage = 0;
    m_pendingPractice = -1;
    m_networkSession = false;
    m_departureNotice.clear();
    m_departureNoticeUntil = 0;
    m_previousPhase = 0;
    m_game.state.ConfigureMap(maps[m_selectedMap].name);
    m_message = "";
    OpenScreen(_next);
}

void Runtime::Connect(int _mode)
{
    if (m_screen == Screen::Connect && m_networkSession)
        return;
    if (_mode >= 2 && m_screen != Screen::Connect)
    {
        m_connectionMode = _mode;
        OpenScreen(Screen::Connect);
    }
    SaveConnectionFields();
    int port = 7777;
    uint32_t code = 0;
#ifndef __EMSCRIPTEN__
    try
    {
        size_t n;
        port = std::stoi(m_connection.port, &n);
        if (n != m_connection.port.size() || port < 1 || port > 65535)
            throw 1;
    }
    catch (...)
    {
        m_message = "Port must be 1-65535";
        return;
    }
#endif
    Simulation validator;
    if (!validator.Add(1, m_connection.playerName))
    {
        m_message = "Name: 1-24 printable characters, no | , ;";
        return;
    }
    if (_mode == 3)
        try
        {
            size_t n;
            code = std::stoul(m_connection.joinCode, &n);
            if (n != m_connection.joinCode.size() || code < 100000 || code > 999999)
                throw 1;
        }
        catch (...)
        {
            m_message = "Relay code must be six digits";
            return;
        }
    auto config = m_game.state.config;
    m_game.net.Disconnect();
    m_game.Reset();
    ApplyTuning(m_game.state);
    WireWorld();
    m_practice = false;
    m_game.state.config = config;
    m_game.state.ConfigureMap(maps[m_selectedMap].name);
    // Explicit game-owned lobby path, never NetworkSession's boat_lobby default.
    bool ok = false;
    const auto target = MapPath(m_selectedMap);
    if (_mode == 0)
        ok = m_game.net.Host(port, m_connection.playerName, target);
    if (_mode == 1)
        ok = m_game.net.Join(m_connection.hostAddress, port, m_connection.playerName, target);
    if (_mode == 2)
        ok = m_game.net.HostRelay(m_connection.relayAddress, port, m_connection.playerName, target, 32);
    if (_mode == 3)
        ok = m_game.net.JoinRelay(m_connection.relayAddress, code, port, m_connection.playerName, target);
    m_networkSession = ok;
    // Async join/relay keeps the setup scene usable until the handshake loads
    // the real host scene. A requested map is not yet a loaded map.
    if (ok && _mode == 0)
        m_loadedPath = target;
    if (ok && _mode < 2)
    {
        m_screen = Screen::Lobby;
        m_focusedRow = 0;
        m_menu = true;
    }
    m_message = ok
        ? (_mode == 2 ? "Connecting to relay to create room..." :
           _mode == 3 ? "Connecting to relay to join room..." : "Waiting for players")
        : m_game.net.GetLastNetworkError();
}

void Runtime::ToggleReady(std::uint32_t _id)
{
    const auto player = m_game.state.players.find(_id);
    if (player != m_game.state.players.end())
        Send("ready", player->second.ready ? "0" : "1");
}

void Runtime::ClearInputFocus()
{
    if (auto *ui = m_app.scene.GetSystem<UIInteractionSystem>())
        ui->FocusInputField(nullptr);
}

void Runtime::SaveConnectionFields()
{
    if (const auto *fields = m_view.Fields())
        m_connection = {fields->playerName, fields->hostAddress, fields->relayAddress,
                        fields->port, fields->joinCode};
}

void Runtime::RestoreConnectionFields()
{
    auto *fields = m_view.Fields();
    if (!fields)
        return;

    if (!m_connectionInitialized)
    {
        const auto relayAddress = m_connection.relayAddress;
        SaveConnectionFields();
        if (!relayAddress.empty())
            m_connection.relayAddress = relayAddress;
        if (const auto *port = std::getenv("RTM_PORT"))
            m_connection.port = port;
        m_connectionInitialized = true;
    }

    fields->playerName = m_connection.playerName;
    fields->hostAddress = m_connection.hostAddress;
    fields->relayAddress = m_connection.relayAddress;
    fields->port = m_connection.port;
    fields->joinCode = m_connection.joinCode;
}

Runtime *Runtime::ForMenuAction(const UIActionContext &_context)
{
    auto source = _context.sourceEntity;
    if (!source || !source.IsActive() || !source.scene.app)
        return nullptr;
    auto *game = static_cast<Runtime *>(source.scene.app->GetGameCodeData());
    if (!game || (!game->m_menu && game->m_game.state.phase != Phase::Lobby))
        return nullptr;

    if (const auto *view = source.GetScript<MenuButton>())
    {
        const auto row = std::ranges::find(game->m_visibleRows, view->row);
        if (row == game->m_visibleRows.end())
            return nullptr;
        game->m_focusedRow = static_cast<int>(row - game->m_visibleRows.begin());
    }
    game->ClearInputFocus();
    ++game->m_menuActions;
    return game;
}

void Runtime::ChooseConnectionMode(int _mode)
{
    m_connectionMode = _mode;
    OpenScreen(Screen::Connect);
}

void Runtime::AdjustMenuVolume(int _channel, const UIActionContext &_context)
{
    if (_context.payloadType == "keyboard")
        SetVolume(_channel, -1.f, _context.payloadValue == "left" ? -1 : 1);
    else
    {
        auto source = _context.sourceEntity;
        const auto *slider = source.GetScript<MenuButton>();
        SetVolume(_channel, slider ? slider->VolumeAt(_context.pointerPosition) : -1.f, 1);
    }
}

void Runtime::UpdateMenus(bool _inputFieldHandledKey)
{
    auto &input = m_app.scene.GetInputManager();
    auto &state = m_game.state;
    if (input.Action(InputAction::UICancel).pressed)
    {
        if (_inputFieldHandledKey)
        {
            ClearInputFocus();
            return;
        }
        if (m_screen == Screen::Gameplay)
            OpenScreen(Screen::Pause);
        else if (m_screen == Screen::Pause)
            OpenScreen(Screen::Gameplay);
        else if (m_screen == Screen::Connect)
        {
            if (m_networkSession)
                LeaveSession(Screen::Multiplayer);
            else
                OpenScreen(Screen::Multiplayer);
        }
        else if (m_screen == Screen::Settings)
            OpenScreen(m_settingsReturn);
        else if (m_screen == Screen::LevelSelect)
            OpenScreen(m_levelReturn);
        else if (m_screen == Screen::Multiplayer)
            OpenScreen(Screen::MainMenu);
        else if (m_screen == Screen::Lobby || m_screen == Screen::Results)
            LeaveSession();
    }
    if (input.JustPressedKey(Key::F10))
    {
        LeaveSession();
    }
    const float navigationValue = input.Action(InputAction::UINavigate).value.y;
    const int navigation = navigationValue > .5f ? -1 : navigationValue < -.5f ? 1 : 0;
    const int previousNavigation = m_lastNavigation;
    m_lastNavigation = navigation;
    if (const auto *focused = m_view.FocusedInput())
        if (const auto *row = focused->GetScript<MenuButton>())
            if (const auto match = std::ranges::find(m_visibleRows, row->row); match != m_visibleRows.end())
                m_focusedRow = static_cast<int>(match - m_visibleRows.begin());
    if (m_menu || state.phase == Phase::Lobby)
    {
        m_menu = true;
        if ((input.JustPressedKey(Key::TAB) || (navigation && navigation != previousNavigation)) &&
            !m_visibleRows.empty())
        {
            ClearInputFocus();
            const auto count = static_cast<int>(m_visibleRows.size());
            m_focusedRow = (m_focusedRow + (navigation == -1 ? -1 : 1) + count) % count;
        }
        if (_inputFieldHandledKey)
        {
            if (input.Action(InputAction::UIAccept).pressed)
                ClearInputFocus();
            return;
        }
        if (m_focusedRow >= 0 && m_focusedRow < int(m_visibleRows.size()))
        {
            // The callback can switch screens and clear the row list.
            const auto row = m_visibleRows[m_focusedRow];
            if (input.Action(InputAction::UIAccept).pressed)
                m_view.ActivateMenu(row);
            else if (input.JustPressedKey(Key::LEFT))
                m_view.ActivateMenu(row, "left");
            else if (input.JustPressedKey(Key::RIGHT))
                m_view.ActivateMenu(row, "right");
        }
        if (!m_view.FocusedInput())
        {
            if (input.JustPressedKey(Key::F1))
                Connect(0);
            if (input.JustPressedKey(Key::F2))
                Connect(1);
            if (input.JustPressedKey(Key::F3))
                Connect(2);
            if (input.JustPressedKey(Key::F4))
                Connect(3);
            if (input.JustPressedKey(Key::F7))
                StartPractice();
        }
    }
}

bool Runtime::CanConfigureLobby() const
{
    return m_game.state.phase == Phase::Lobby && (m_game.net.IsOffline() || m_game.net.IsHost()) &&
           (!m_networkSession || m_game.net.IsHost());
}

void Runtime::ChangeMatchSetting(bool _lives, int _step)
{
    if (!CanConfigureLobby())
        return;
    auto &config = m_game.state.config;
    int &value = _lives ? config.lives : config.builds;
    value = Clamp(value + _step, 1, _lives ? RulesConfig::maxLives : RulesConfig::maxBuilds);
}

void Runtime::TogglePrimaryWeapon(int _weapon)
{
    if (!CanConfigureLobby())
        return;
    m_primaryWeapons ^= 1u << _weapon;
    m_game.state.config.primaryWeapons = m_primaryWeapons;
    PlayerPrefs::SetInt("rtm.primaryWeapons", int(m_primaryWeapons));
}

void Runtime::SelectMap(int _map)
{
    if (!CanConfigureLobby() || _map < 0 || _map >= mapCount)
        return;
    const bool changed = _map != m_selectedMap;
    m_selectedMap = _map;
    m_game.state.ConfigureMap(maps[_map].name);
    OpenScreen(m_levelReturn);
    if (changed && m_levelReturn == Screen::Lobby)
        LoadMap();
}

void Runtime::SetVolume(int _channel, float _volume, int _step)
{
    auto &audio = GetProjectConfig();
    float *levels[] = {&audio.volume, &audio.musicVolume, &audio.sfxVolume};
    const char *keys[] = {"rtm.master", "rtm.music", "rtm.sfx"};
    auto &level = *levels[_channel];
    const float nextLevel = _volume >= 0 ? _volume : Clamp01(Round(level * 10.f + _step) / 10.f);
    if (level == nextLevel)
        return;
    level = nextLevel;
    PlayerPrefs::SetFloat(keys[_channel], level);
    AudioManager::RefreshMixLevels();
}
