#include <Canis/AssetManager.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/Canis.hpp>
#include <Canis/InputManager.hpp>
#include <Canis/PlayerPrefs.hpp>
#include <Canis/Window.hpp>
#include <InputActions.generated.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/Runtime.hpp>
#include <SDL3/SDL.h>
#include <algorithm>

namespace RigTheMap
{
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
    EndMenuEdit();
    m_screen = _next;
    m_field = _next == Screen::LevelSelect ? m_selectedMap : 0;
    m_menu = _next != Screen::Gameplay;
    m_visibleActions.clear();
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
void Runtime::LeaveSession()
{
    m_game.net.Disconnect();
    m_game.Reset();
    ApplyTuning(m_game.state);
    m_practice = false;
    m_lobbyPage = 0;
    m_pendingPractice = -1;
    m_networkSession = false;
    m_previousPhase = 0;
    m_game.state.ConfigureMap(maps[m_selectedMap].name);
    m_message = "";
    OpenScreen(Screen::MainMenu);
}

void Runtime::Connect(int _mode)
{
    int port = 0;
    uint32_t code = 0;
    try
    {
        size_t n;
        port = std::stoi(m_fields[2], &n);
        if (n != m_fields[2].size() || port < 1 || port > 65535)
            throw 1;
    }
    catch (...)
    {
        m_message = "Port must be 1-65535";
        return;
    }
    Simulation validator;
    if (!validator.Add(1, m_fields[0]))
    {
        m_message = "Name: 1-24 printable characters, no | , ;";
        return;
    }
    if (_mode == 3)
        try
        {
            size_t n;
            code = std::stoul(m_fields[3], &n);
            if (n != m_fields[3].size() || code < 100000 || code > 999999)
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
        ok = m_game.net.Host(port, m_fields[0], target);
    if (_mode == 1)
        ok = m_game.net.Join(m_fields[1], port, m_fields[0], target);
    if (_mode == 2)
        ok = m_game.net.HostRelay(m_relayAddress, port, m_fields[0], target, 32);
    if (_mode == 3)
        ok = m_game.net.JoinRelay(m_relayAddress, code, port, m_fields[0], target);
    m_networkSession = ok;
    // Async join/relay keeps the setup scene usable until the handshake loads
    // the real host scene. A requested map is not yet a loaded map.
    if (ok && _mode == 0)
        m_loadedPath = target;
    if (ok)
    {
        m_screen = Screen::Lobby;
        m_field = 0;
        m_menu = true;
    }
    m_message = ok ? "Waiting for players / handshake" : m_game.net.GetLastNetworkError();
}

void Runtime::ToggleReady(std::uint32_t _id)
{
    const auto player = m_game.state.players.find(_id);
    if (player != m_game.state.players.end())
        Send("ready", player->second.ready ? "0" : "1");
}

void Runtime::EndMenuEdit()
{
    if (m_textInputWindow)
        if (auto *window = SDL_GetWindowFromID(m_textInputWindow))
            SDL_StopTextInput(window);
    m_textInputWindow = 0;
    m_editing = false;
    m_replaceFieldText = false;
}

std::string &Runtime::MenuField(int _index)
{
    return _index == 1 && m_connectionMode > 1 ? m_relayAddress : m_fields[_index];
}

void Runtime::UpdateMenuField(int _action)
{
    auto &input = m_app.scene.GetInputManager();
    if (auto *window = SDL_GetWindowFromID(m_textInputWindow);
        window && SDL_GetKeyboardFocus() == window && !SDL_TextInputActive(window))
        SDL_StartTextInput(window);

    auto &value = MenuField(_action);
    if ((input.GetKey(Key::LCTRL) || input.GetKey(Key::RCTRL)) && input.JustPressedKey(Key::A))
        m_replaceFieldText = true;
    if (input.JustPressedKey(Key::BACKSPACE) || input.JustPressedKey(Key::DELETE))
    {
        if (m_replaceFieldText || input.JustPressedKey(Key::DELETE))
            value.clear();
        else if (!value.empty())
            value.pop_back();
        m_replaceFieldText = false;
    }

    constexpr std::size_t fieldLimits[] = {24, 96, 5, 6};
    for (unsigned char c : input.GetTextInput())
    {
        if (c < 32 || c > 126 || (_action >= 2 && (c < '0' || c > '9')))
            continue;
        if (m_replaceFieldText)
        {
            value.clear();
            m_replaceFieldText = false;
        }
        if (value.size() < fieldLimits[_action])
            value += char(c);
    }
}

void Runtime::UpdateMenus(std::uint32_t _id)
{
    auto &input = m_app.scene.GetInputManager();
    auto &window = m_app.scene.GetWindow();
    auto &state = m_game.state;
    if (input.Action(InputAction::UICancel).pressed)
    {
        if (m_editing)
        {
            EndMenuEdit();
            return;
        }
        if (m_screen == Screen::Gameplay)
            OpenScreen(Screen::Pause);
        else if (m_screen == Screen::Pause)
            OpenScreen(Screen::Gameplay);
        else if (m_screen == Screen::Connect)
            OpenScreen(Screen::Multiplayer);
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
    if (m_menu || state.phase == Phase::Lobby)
    {
        m_menu = true;
        if ((input.JustPressedKey(Key::TAB) || (navigation && navigation != previousNavigation)) &&
            !m_visibleActions.empty())
        {
            EndMenuEdit();
            const auto count = static_cast<int>(m_visibleActions.size());
            m_field = (m_field + (navigation == -1 ? -1 : 1) + count) % count;
        }
        const auto selection = m_view.ConsumeMenuAction();
        const auto clicked = std::ranges::find(m_visibleActions, selection.action);
        const int previousField = m_field;
        const bool activate = input.Action(InputAction::UIAccept).pressed || clicked != m_visibleActions.end();
        if (clicked != m_visibleActions.end())
        {
            m_field = static_cast<int>(clicked - m_visibleActions.begin());
            ++m_menuActions;
        }
        int action = m_field >= 0 && m_field < int(m_visibleActions.size()) ? m_visibleActions[m_field] : -1;
        if (activate && action >= 0)
        {
            if (action < 4)
            {
                if (m_editing && previousField == m_field)
                {
                    if (clicked == m_visibleActions.end())
                        EndMenuEdit();
                }
                else
                {
                    EndMenuEdit();
                    auto *textWindow = SDL_GetKeyboardFocus();
                    if (!textWindow)
                        textWindow = static_cast<SDL_Window *>(window.GetSDLWindow());
                    m_editing = SDL_StartTextInput(textWindow);
                    if (m_editing)
                    {
                        m_textInputWindow = SDL_GetWindowID(textWindow);
                        m_replaceFieldText = true;
                    }
                }
            }
            else
            {
                EndMenuEdit();
                if (action >= 4 && action < 8)
                    Connect(action - 4);
                if (action == 8)
                    StartPractice(true);
                if (action == 9)
                    ToggleReady(_id);
                if (action == 10)
                {
                    if (m_game.net.IsHost())
                        Send("start");
                    else
                        m_message = "Only the host can start the match";
                }
                if (action == 11 && CanConfigureLobby())
                {
                    m_levelReturn = m_screen;
                    OpenScreen(Screen::LevelSelect);
                }
                if (action >= 40 && action < 40 + mapCount)
                    SelectMap(action - 40);
                if (action == 45)
                    OpenScreen(m_levelReturn);
                if (action >= 46 && action <= 49)
                    ChangeMatchSetting(action <= 47, action % 2 == 0 ? -1 : 1);
                if (action == 50 || action == 51)
                    m_lobbyPage += action == 50 ? -1 : 1;
                if (action >= primaryWeaponToggleAction && action < primaryWeaponToggleAction + primaryWeaponCount)
                    TogglePrimaryWeapon(action - primaryWeaponToggleAction);
                if (action == 14)
                    Send("return");
                if (action == 15)
                    LeaveSession();
                if (action == 16 && state.players.contains(_id))
                    Send("team", std::to_string(1 - state.players.at(_id).team));
                if (action == 20)
                    OpenScreen(Screen::Multiplayer);
                if (action == 33 || action == 34)
                {
                    m_joining = action == 34;
                    OpenScreen(Screen::Multiplayer);
                }
                if (action == 35)
                    OpenScreen(Screen::MainMenu);
                if (action >= 21 && action <= 24)
                {
                    m_connectionMode = action - 21;
                    OpenScreen(Screen::Connect);
                }
                if (action == 25)
                    OpenScreen(Screen::Gameplay);
                if (action == 26 && m_practice)
                    StartPractice(true);
                if (action == 27)
                {
                    m_settingsReturn = m_screen;
                    OpenScreen(Screen::Settings);
                }
                if (action == 28)
                    OpenScreen(m_settingsReturn);
                if (action == 29)
                    m_app.scene.QuitGame();
                if (action >= 30 && action <= 32)
                    SetVolume(action - 30, selection.volume, 1);
            }
        }
        if (!activate && action >= 30 && action <= 32 &&
            (input.JustPressedKey(Key::LEFT) || input.JustPressedKey(Key::RIGHT)))
            SetVolume(action - 30, -1.f, input.JustPressedKey(Key::LEFT) ? -1 : 1);
        if (m_editing && action >= 0 && action < 4)
            UpdateMenuField(action);
        if (!m_editing)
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
} // namespace RigTheMap
