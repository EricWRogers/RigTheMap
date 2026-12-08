#pragma once

#include <Multiplayer/NetworkGame.hpp>
#include <Canis/NetworkRequest.hpp>
#include <Presentation.hpp>
#include <array>
class Runtime
{
  public:
    explicit Runtime(Canis::App &_app);
    ~Runtime();
    void Update(float _deltaTime);
    static Runtime *ForMenuAction(const Canis::UIActionContext &_context);

  private:
    friend class MainMenu;
    friend class LobbyMenu;
    friend class SettingsMenu;
    friend class ConnectionMenu;
    friend class PauseMenu;
    friend class MapChoice;

    Canis::App &m_app;
    NetworkGame m_game;
    MatchAssets m_assets;
    Presentation m_view;
    bool m_initialized = false;
    bool m_attemptedBootstrap = false;
    bool m_created = false, m_menu = true, m_practice = false, m_demo = false,
         m_validating = false;
    bool m_localStartupHandled = false, m_networkSession = false;
    using Screen = MenuScreen;
    Screen m_screen = Screen::MainMenu;
    int m_connectionMode = 0, m_pendingPractice = -1;
    unsigned m_primaryWeapons = RulesConfig::allPrimaryWeapons;
    std::vector<std::string> m_visibleRows;
    const char *ScreenName() const;
    void OpenScreen(Screen);
    void LeaveSession(Screen _next = Screen::MainMenu);
    int m_focusedRow = 0, m_selectedMap = 0;
    void ChooseConnectionMode(int _mode);
    void AdjustMenuVolume(int _channel, const Canis::UIActionContext &_context);
    bool m_hadInputFocus = false;
    int m_lastNavigation = 0;
    bool m_menuMusicPlaying = false;
    Screen m_settingsReturn = Screen::MainMenu;
    Screen m_levelReturn = Screen::MainMenu;
    bool m_joining = false;
    int m_lobbyPage = 0;
    struct ConnectionSettings
    {
        std::string playerName = "Player";
        std::string hostAddress = "127.0.0.1";
        std::string relayAddress;
        std::string port = "7777";
        std::string joinCode;
    } m_connection;
    bool m_connectionInitialized = false;
    std::string m_message, m_loadedPath;
    std::string m_departureNotice;
    float m_departureNoticeUntil = 0;
    float m_yaw = 0, m_pitch = 0, m_clock = 0;
    float m_nextConfigBroadcast = 0;
    std::array<int, 3> m_publishedConfig{};
    int m_previousPhase = 0, m_menuActions = 0;
    unsigned m_groundHits = 0, m_wallHits = 0, m_blockedMoves = 0, m_groundedMoves = 0;
    void Connect(int);
    void Send(const std::string &, const std::string & = "");
    template<class T>
    void Send(Canis::NetworkRequest<T> _request, const T &_payload = {})
    {
        Send(std::string(_request.name), _request.Encode(_payload));
    }
    void StartPractice(bool _build = false);
    void PracticeTick(float);
    void CyclePracticeWeapon(int _direction);
    bool m_practiceFloor = false, m_practiceSight = false;
    float m_practiceTime = 0, m_localMovement = 0, m_botMovement = 0, m_localDamage = 0;
    unsigned m_localShots = 0, m_localReloads = 0, m_localRespawns = 0;
    int m_practicePhase = -1;
    void UpdateSession();
    bool PrepareScene();
    void UpdateMenus(bool _inputFieldHandledKey);
    void RestoreConnectionFields();
    void SaveConnectionFields();
    void ClearInputFocus();
    void UpdatePlayer(std::uint32_t _id, float _deltaTime);
    void DrawScreen(std::uint32_t _id, float _deltaTime);
    void ToggleReady(std::uint32_t _id);
    bool CanConfigureLobby() const;
    void ChangeMatchSetting(bool _lives, int _step);
    void TogglePrimaryWeapon(int _weapon);
    void SelectMap(int _map);
    void SetVolume(int _channel, float _volume, int _step);
    bool Initialize();
    MatchDirector *FindMatchDirector() const;
    void ApplyTuning(Simulation &_match) const;
    std::string MapPath(int _index) const;
    void ReadTeamSpawns(Simulation &_match);
    void LoadMap();
    void WireWorld();
    Vec3 ResolveMove(Vec3, Vec3);
    float Ray(Vec3, Vec3, float);
    void ValidateWorld();
};
