#include <Canis/AudioManager.hpp>
#include <Canis/Canis.hpp>
#include <Maps.hpp>
#include <Runtime.hpp>
#include <array>
#include <iomanip>
#include <sstream>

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
    frame.connectionMode = m_connectionMode;
    frame.joining = m_joining;
    frame.hosting = m_game.net.IsHost();
    frame.practice = m_practice;
    if (m_clock < m_departureNoticeUntil)
        frame.notice = m_departureNotice;
    m_visibleRows.clear();
    const auto row = [&](std::string _key, std::string _label, bool _enabled = true, float _volume = -1.f) {
        frame.options.push_back({_key, std::move(_label), _enabled, _volume});
        if (_enabled)
            m_visibleRows.push_back(std::move(_key));
    };
    const auto player = state.players.find(_id);
    switch (m_screen)
    {
    case Screen::MainMenu:
        row("Play local", "Play Local");
        row("Player name", "");
        row("Choose map", MapLabel(m_selectedMap));
        row("Create", "Create");
        row("Join", "Join");
        row("Join code", "");
        row("Settings", "Settings");
        row("Quit", "Quit");
        break;
    case Screen::Settings:
    {
        frame.title = "Audio Settings";
        const auto &audio = GetProjectConfig();
        row("Master volume", "", true, audio.volume);
        row("Effects volume", "", true, audio.sfxVolume);
        row("Music volume", "", true, audio.musicVolume);
        const bool canEdit = CanConfigureLobby();
        row("Fewer lives", "-", canEdit && state.config.lives > 1);
        row("More lives", "+", canEdit && state.config.lives < RulesConfig::maxLives);
        row("Fewer placements", "-", canEdit && state.config.builds > 1);
        row("More placements", "+", canEdit && state.config.builds < RulesConfig::maxBuilds);
        for (int weapon = 0; weapon < primaryWeaponCount; ++weapon)
        {
            const bool enabled = state.config.PrimaryEnabled(weapon);
            row(weaponRows[weapon], std::string(weaponRows[weapon]) + (enabled ? "  On" : "  Off"),
                canEdit);
        }
        frame.status = std::to_string(state.config.lives);
        frame.detail = std::to_string(state.config.builds);
        row("Back", "Back");
        break;
    }
    case Screen::LevelSelect:
        frame.title = "Map Name";
        for (int index = 0; index < mapCount; ++index)
            row(std::string(maps[index].name), MapLabel(index) + (index == m_selectedMap ? "  [Selected]" : ""));
        row("Back", "Back");
        break;
    case Screen::Multiplayer:
        frame.title = m_joining ? "Join Game" : "Create Game";
        if (m_joining)
        {
            row("Join with code", "Join with Code");
#ifndef __EMSCRIPTEN__
            row("Join by address", "Join by Address");
#endif
        }
        else
        {
            row("Create relay lobby", "Create Relay Lobby");
#ifndef __EMSCRIPTEN__
            row("Create LAN lobby", "Create LAN Lobby");
#endif
        }
        row("Back", "Back");
        break;
    case Screen::Connect:
    {
        constexpr std::array titles{"Create LAN Lobby", "Join by Address", "Create Relay Lobby", "Join with Code"};
        frame.title = titles[m_connectionMode];
        row("Player name", "");
        if (m_connectionMode != 0)
            row("Address", "");
#ifndef __EMSCRIPTEN__
        row("Port", "");
#endif
        if (m_connectionMode == 3)
            row("Join code", "");
        row("Connect", m_networkSession ? "Connecting..." : m_connectionMode % 2 ? "Join Game" : "Create Game",
            !m_networkSession);
        row("Back", m_networkSession ? "Cancel" : "Back");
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
        frame.status = frame.notice.empty() ? roster.str() : frame.notice + "\n" + roster.str();
        const auto code = m_game.net.GetLobbyCode();
        frame.detail = code ? "Join Code: " + std::to_string(code) : "LAN Lobby   /   Port " + m_connection.port;

        row("Ready", "Ready", player != state.players.end());
        if (host)
            row("Start", "Start", ready && teams[0] && teams[1]);
        row("Choose map", MapLabel(m_selectedMap), host);
        if (player != state.players.end())
            row("Switch team", player->second.team == 0 ? "Team: Blue" : "Team: Green");
        if (host)
            row("Settings", "Settings");
        row("Leave", "Leave Lobby");
        if (lastPage > 0)
        {
            row("Previous players", "Previous Players", m_lobbyPage > 0);
            row("More players", "More Players", m_lobbyPage < lastPage);
        }
        break;
    }
    case Screen::Pause:
        frame.title = "Paused";
        row("Resume", "Resume Game");
        row("Settings", "Settings");
        if (!m_practice && m_game.net.IsHost())
            row("Return to lobby", "Return to Lobby");
        row("Leave", "Main Menu");
        break;
    case Screen::Results:
        if (state.EndedByForfeit())
            frame.title = state.winner == 0 ? "Blue Wins by Forfeit" : "Green Wins by Forfeit";
        else
            frame.title = state.winner == 0 ? "Blue Wins" : state.winner == 1 ? "Green Wins" : "Draw";
        frame.status = "Blue " + std::to_string(state.wins[0]) + "   /   Green " + std::to_string(state.wins[1]);
        if (m_practice)
            row("Play again", "Play Again");
        else if (m_game.net.IsHost())
            row("Return to lobby", "Return to Lobby");
        row("Leave", "Main Menu");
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
    if (!m_visibleRows.empty())
    {
        m_focusedRow = Clamp(m_focusedRow, 0, int(m_visibleRows.size()) - 1);
        frame.focusedRow = m_visibleRows[m_focusedRow];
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
                _deltaTime, m_game.net.IsOffline() ? nullptr : &m_game.Motion(),
                m_game.net.IsClient(), m_game.PlacementGeneration(), m_game.PredictedFeet(_deltaTime), m_game.LatestCameraFeet());
}
