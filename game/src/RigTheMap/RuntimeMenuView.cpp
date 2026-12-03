#include <Canis/AudioManager.hpp>
#include <Canis/Canis.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/Runtime.hpp>
#include <array>
#include <iomanip>
#include <sstream>

namespace RigTheMap
{
using namespace Canis;

namespace
{
std::string MapLabel(int _map)
{
    if (maps[_map].name == "IFestMap1")
        return "IndieFest";
    return std::string(maps[_map].name);
}
}

void Runtime::DrawScreen(std::uint32_t _id, float _deltaTime)
{
    const auto &state = m_game.state;
    MenuFrame frame{m_screen};
    m_visibleActions.clear();
    const auto row = [&](int _action, std::string _label, bool _enabled = true, float _volume = -1.f) {
        frame.options.push_back({_action, std::move(_label), _enabled, _volume});
        if (_enabled)
            m_visibleActions.push_back(_action);
    };
    const auto field = [&](int _index) {
        return MenuField(_index) + (m_editing && m_field == int(m_visibleActions.size()) ? " _" : "");
    };
    const auto player = state.players.find(_id);
    switch (m_screen)
    {
    case Screen::MainMenu:
        row(8, "Play Local");
        row(0, field(0));
        row(11, MapLabel(m_selectedMap));
        row(33, "Create");
        row(34, "Join");
        row(3, field(3));
        row(27, "Settings");
        row(29, "Quit");
        break;
    case Screen::Settings:
    {
        frame.title = "Audio Settings";
        const auto &audio = GetProjectConfig();
        row(30, "", true, audio.volume);
        row(32, "", true, audio.sfxVolume);
        row(31, "", true, audio.musicVolume);
        const bool canEdit = CanConfigureLobby();
        row(46, "-", canEdit && state.config.lives > 1);
        row(47, "+", canEdit && state.config.lives < RulesConfig::maxLives);
        row(48, "-", canEdit && state.config.builds > 1);
        row(49, "+", canEdit && state.config.builds < RulesConfig::maxBuilds);
        constexpr std::array names{"Rifle", "Shark Launcher", "Hammer", "Shotgun"};
        for (int weapon = 0; weapon < primaryWeaponCount; ++weapon)
        {
            const bool enabled = state.config.PrimaryEnabled(weapon);
            row(primaryWeaponToggleAction + weapon, std::string(names[weapon]) + (enabled ? "  On" : "  Off"),
                canEdit);
        }
        frame.status = std::to_string(state.config.lives);
        frame.detail = std::to_string(state.config.builds);
        row(28, "Back");
        break;
    }
    case Screen::LevelSelect:
        frame.title = "Map Name";
        for (int index = 0; index < mapCount; ++index)
            row(40 + index, MapLabel(index) + (index == m_selectedMap ? "  [Selected]" : ""));
        row(45, "Back");
        break;
    case Screen::Multiplayer:
        frame.title = m_joining ? "Join Game" : "Create Game";
        if (m_joining)
        {
            row(24, "Join with Code");
            row(22, "Join by Address");
        }
        else
        {
            row(23, "Create Relay Lobby");
            row(21, "Create LAN Lobby");
        }
        row(35, "Back");
        break;
    case Screen::Connect:
    {
        constexpr std::array titles{"Create LAN Lobby", "Join by Address", "Create Relay Lobby", "Join with Code"};
        frame.title = titles[m_connectionMode];
        row(0, "Player name    " + field(0));
        if (m_connectionMode != 0)
            row(1, std::string(m_connectionMode > 1 ? "Relay address    " : "Host address    ") + field(1));
        row(2, "Port    " + field(2));
        if (m_connectionMode == 3)
            row(3, "Join code    " + field(3));
        row(4 + m_connectionMode, m_connectionMode % 2 ? "Join Game" : "Create Game");
        row(20, "Back");
        break;
    }
    case Screen::Lobby:
    {
        frame.title = "Game Lobby";
        const bool host = m_game.net.IsHost();
        std::array<bool, 2> teams{};
        bool ready = !state.players.empty();
        constexpr int playersPerPage = 10;
        const int lastPage = Max(0, (int(state.players.size()) - 1) / playersPerPage);
        m_lobbyPage = Clamp(m_lobbyPage, 0, lastPage);
        const int first = playersPerPage * m_lobbyPage;
        int index = 0;
        std::ostringstream roster;
        for (const auto &[playerId, entry] : state.players)
        {
            teams[entry.team] = true;
            ready &= entry.ready;
            const int position = index++;
            if (position < first || position >= first + playersPerPage)
                continue;
            roster << std::left << std::setw(21) << (entry.name.substr(0, 16) + (playerId == _id ? " (You)" : ""))
                   << std::setw(13) << (entry.ready ? "Ready" : "Not Ready")
                   << (entry.team == 0 ? "Team: Blue" : "Team: Green") << '\n';
        }
        frame.status = roster.str();
        const auto code = m_game.net.GetLobbyCode();
        frame.detail = code ? "Join Code: " + std::to_string(code) : "LAN Lobby   /   Port " + m_fields[2];

        row(9, "Ready", player != state.players.end());
        if (host)
            row(10, "Start", ready && (state.players.size() == 1 || (teams[0] && teams[1])));
        row(11, MapLabel(m_selectedMap), host);
        if (player != state.players.end())
            row(16, player->second.team == 0 ? "Team: Blue" : "Team: Green");
        if (host)
            row(27, "Settings");
        row(15, "Leave Lobby");
        if (lastPage > 0)
        {
            row(50, "Previous Players", m_lobbyPage > 0);
            row(51, "More Players", m_lobbyPage < lastPage);
        }
        break;
    }
    case Screen::Pause:
        frame.title = "Paused";
        row(25, "Resume Game");
        row(27, "Settings");
        if (!m_practice && m_game.net.IsHost())
            row(14, "Return to Lobby");
        row(15, "Main Menu");
        break;
    case Screen::Results:
        frame.title = state.winner == 0 ? "Blue Wins" : state.winner == 1 ? "Green Wins" : "Draw";
        frame.status = "Blue " + std::to_string(state.wins[0]) + "   /   Green " + std::to_string(state.wins[1]);
        if (m_practice)
            row(26, "Play Again");
        else if (m_game.net.IsHost())
            row(14, "Return to Lobby");
        row(15, "Main Menu");
        break;
    default:
        break;
    }

    if (m_screen == Screen::Connect)
        frame.status = m_game.net.GetStatusText();
    if (m_screen == Screen::Connect || m_screen == Screen::MainMenu)
    {
        const auto error = m_game.net.GetLastNetworkError();
        if (!error.empty())
            frame.status = error;
        else if (!m_message.empty())
            frame.status = m_message;
    }
    if (!m_visibleActions.empty())
    {
        m_field = Clamp(m_field, 0, int(m_visibleActions.size()) - 1);
        frame.focusedAction = m_visibleActions[m_field];
    }

    const bool playMusic = m_screen == Screen::MainMenu || m_screen == Screen::Multiplayer ||
                           m_screen == Screen::Connect || m_screen == Screen::Lobby ||
                           m_screen == Screen::LevelSelect ||
                           (m_screen == Screen::Settings && m_settingsReturn != Screen::Pause);
    if (playMusic != m_menuMusicPlaying)
    {
        if (playMusic)
            AudioManager::PlayMusic(m_assets.menuMusic, -1, .35f);
        else
            AudioManager::StopMusic();
        m_menuMusicPlaying = playMusic;
    }
    m_view.Draw(state, _id, frame, m_menu || state.phase == Phase::Lobby, {m_yaw, m_pitch},
                m_placementNotice, _deltaTime, m_game.net.IsOffline() ? nullptr : &m_game.Motion(),
                m_game.net.IsClient(), m_game.PredictedFeet(_deltaTime));
}
} // namespace RigTheMap
