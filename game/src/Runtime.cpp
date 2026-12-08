#include <Construction/ConstructionRequests.hpp>
#include <Canis/AssetManager.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/Canis.hpp>
#include <Canis/Components.hpp>
#include <Canis/Debug.hpp>
#include <Canis/InputManager.hpp>
#include <Canis/PlayerPrefs.hpp>
#include <Canis/Window.hpp>
#include <InputActions.generated.hpp>
#include <Maps.hpp>
#include <Runtime.hpp>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
using namespace Canis;

Runtime::Runtime(App &_a) : m_app(_a), m_game(_a.GetNetwork()), m_view(_a, m_assets)
{
    auto &audio = GetProjectConfig();
    audio.volume = Clamp(PlayerPrefs::GetFloat("rtm.master", audio.volume), 0.f, 1.f);
    audio.musicVolume = Clamp(PlayerPrefs::GetFloat("rtm.music", audio.musicVolume), 0.f, 1.f);
    audio.sfxVolume = Clamp(PlayerPrefs::GetFloat("rtm.sfx", audio.sfxVolume), 0.f, 1.f);
    AudioManager::RefreshMixLevels();
    const int defaultWeapons = int(RulesConfig::allPrimaryWeapons);
    m_primaryWeapons = Clamp(PlayerPrefs::GetInt("rtm.primaryWeapons", defaultWeapons), 0, defaultWeapons);
    m_demo = std::getenv("RTM_DEMO") != nullptr;
    m_validating = std::getenv("RTM_VALIDATE") != nullptr;
    if (auto name = std::getenv("RTM_MAP"))
        for (int i = 0; i < mapCount; ++i)
            if (name == maps[i].name)
                m_selectedMap = i;
}

MatchDirector *Runtime::FindMatchDirector() const
{
    for (auto *entity : m_app.scene.GetEntities())
        if (auto *director = entity ? entity->GetScript<MatchDirector>() : nullptr)
            return director;
    return nullptr;
}

bool Runtime::Initialize()
{
    if (m_attemptedBootstrap)
        return false;
    m_attemptedBootstrap = true;
    auto *director = FindMatchDirector();
    if (!director)
    {
        Debug::Error("%s: place a MatchDirector in the startup scene", m_app.scene.GetPath().c_str());
        return false;
    }
    if (!director->ReadAssets(m_assets))
        return false;
    m_connection.relayAddress = director->relayAddress;
#ifdef __EMSCRIPTEN__
    if (!director->webRelayAddress.empty())
        m_connection.relayAddress = director->webRelayAddress;
#endif
    ApplyTuning(m_game.state);
    m_game.state.ConfigureMap(maps[m_selectedMap].name);
    if (m_demo || m_validating || std::getenv("RTM_LOCAL"))
        LoadMap();
    else
    {
        m_loadedPath = m_app.scene.GetPath();
        m_screen = Screen::MainMenu;
    }
    return true;
}

void Runtime::ApplyTuning(Simulation &_match) const
{
    _match.config = m_assets.rules;
    _match.config.primaryWeapons = m_primaryWeapons;
    _match.movement = m_assets.movement;
    _match.buildingRules = m_assets.buildingRules;
    for (std::size_t slot = 0; slot < m_assets.weaponLoadout.size(); ++slot)
        _match.weaponRules[slot] = m_assets.weaponLoadout[slot].rules;
}

std::string Runtime::MapPath(int _index) const
{
    return AssetManager::ResolvePath(m_assets.maps.at(_index));
}

Runtime::~Runtime()
{
    if (auto *window = m_app.scene.TryGetWindow())
        window->LockMouse(false);
    const bool wasOffline = m_game.net.IsOffline();
    m_game.net.Disconnect();
    if (m_demo)
        std::ofstream("native-smoke-state.txt") << m_game.state.Snapshot();
    if (std::getenv("RTM_REPORT"))
    {
        std::ofstream out("runtime-menu-report.json");
        out << "{\"scene\":" << std::quoted(m_app.scene.GetPath())
            << ",\"offline\":" << (wasOffline ? "true" : "false")
            << ",\"screen\":" << std::quoted(ScreenName())
            << ",\"menu_visible\":" << (m_menu ? "true" : "false")
            << ",\"message\":" << std::quoted(m_message) << ",\"actions\":" << m_menuActions
            << ",\"lives\":" << m_game.state.config.lives << ",\"builds\":" << m_game.state.config.builds
            << ",\"primary_weapons\":" << m_game.state.config.primaryWeapons
            << ",\"phase\":" << int(m_game.state.phase) << ",\"players\":" << m_game.state.players.size()
            << ",\"map\":\"" << m_game.state.mapName << "\",\"remaining\":" << m_game.state.remaining
            << ",\"round\":" << m_game.state.round << ",\"winner\":" << m_game.state.winner
            << ",\"blue_wins\":" << m_game.state.wins[0] << ",\"green_wins\":" << m_game.state.wins[1]
            << ",\"blocks\":" << m_game.state.blocks.size() << ",\"player_state\":[";
        bool first = true;
        for (const auto &[id, p] : m_game.state.players)
        {
            if (!first)
                out << ',';
            first = false;
            out << "{\"id\":" << id << ",\"name\":" << std::quoted(p.name)
                << ",\"team\":" << p.team << ",\"ready\":" << (p.ready ? "true" : "false")
                << ",\"x\":" << p.position.x << ",\"y\":" << p.position.y << ",\"z\":" << p.position.z
                << ",\"health\":" << p.health << ",\"lives\":" << p.lives << ",\"builds\":" << p.builds
                << ",\"ammo\":" << p.weapon.ammo << ",\"kills\":" << p.kills << ",\"deaths\":" << p.deaths
                << ",\"respawn\":" << p.respawn << ",\"weapon\":" << p.selected << ",\"primary\":" << p.primary
                << ",\"building\":" << p.building << ",\"rotation\":" << p.placementRotation << '}';
        }
        out << "],\"local\":{\"shots\":" << m_localShots << ",\"damage\":" << m_localDamage
            << ",\"reloads\":" << m_localReloads << ",\"respawns\":" << m_localRespawns
            << ",\"movement\":" << m_localMovement << ",\"bot_movement\":" << m_botMovement
            << ",\"floor\":" << (m_practiceFloor ? "true" : "false")
            << ",\"line_of_sight\":" << (m_practiceSight ? "true" : "false") << "}}";
        std::ofstream("runtime-state.txt") << m_game.state.Snapshot();
    }
}
void Runtime::Send(const std::string &_action, const std::string &_payload)
{
    if (m_practice)
        m_game.state.Action(1, _action, _payload);
    else
        m_game.Send(_action, _payload);
}
void Runtime::UpdateSession()
{
    // Editor Stop restores the saved menu registry but retains GameCode data.
    // On replay, discard the old session instead of waiting on its lost map.
    if ((m_practice || m_networkSession) &&
        m_loadedPath != AssetManager::ResolvePath(m_assets.mainMenu) &&
        m_app.scene.GetPath() == AssetManager::ResolvePath(m_assets.mainMenu) && !m_view.IsReady())
    {
        LeaveSession();
        m_app.scene.GetWindow().LockMouse(false);
    }
    // Transport is pumped by App, even while the next scene is not ready.
    if (m_networkSession && m_game.net.IsOffline())
    {
        auto reason = m_game.net.GetLastNetworkError();
        const auto retryScreen = m_screen == Screen::Connect ? Screen::Connect : Screen::MainMenu;
        LeaveSession(retryScreen);
        m_message = reason.empty() ? "Session disconnected" : reason;
    }
    else if (m_networkSession && m_screen == Screen::Connect &&
             m_game.net.GetLobbyCode() && m_game.net.GetLocalClientId())
    {
        m_message.clear();
        OpenScreen(Screen::Lobby);
    }
    if (m_networkSession)
    {
        const auto departures = m_game.net.ConsumeDepartedPlayers();
        if (!departures.empty())
        {
            m_departureNotice = departures.size() == 1 ? departures.front().name + " left" :
                                                        std::to_string(departures.size()) + " players left";
            m_departureNoticeUntil = m_clock + 4.f;
        }
    }
    if (m_game.net.IsHost())
    {
        const auto &rules = m_game.state.config;
        const std::array config{m_selectedMap, rules.lives, rules.builds};
        if (config != m_publishedConfig || m_clock >= m_nextConfigBroadcast)
        {
            m_game.net.PublishGameState("rtm_runtime_config", std::to_string(config[0]) + " " +
                                            std::to_string(config[1]) + " " + std::to_string(config[2]));
            m_publishedConfig = config;
            m_nextConfigBroadcast = m_clock + .25f;
        }
    }
    else
        m_nextConfigBroadcast = 0;
    if (m_game.net.IsClient())
    {
        std::string config;
        int map, lives, count;
        char extra;
        if (m_game.net.TryGetGameState("rtm_runtime_config", config))
        {
            std::istringstream in(config);
            if ((in >> map >> lives >> count) && !(in >> extra) && map >= 0 && map < mapCount && lives >= 1 &&
                lives <= 10 && count >= 1 && count <= 10)
            {
                m_game.state.config.lives = lives;
                m_game.state.config.builds = count;
                if (m_selectedMap != map)
                {
                    m_game.state.ConfigureMap(maps[map].name);
                    m_selectedMap = map;
                    LoadMap();
                }
            }
        }
    }
    // WELCOME can load a different host map before config replication arrives.
    if (m_networkSession)
        for (int map = 0; map < mapCount; ++map)
        {
            auto path = MapPath(map);
            if (m_game.net.GetLobbyScene() == path && m_app.scene.GetPath() == path && m_loadedPath != path)
            {
                m_selectedMap = map;
                m_loadedPath = path;
                m_created = false;
            }
        }
}

bool Runtime::PrepareScene()
{
    bool sceneReady = m_app.scene.GetPath() == m_loadedPath;
    // Canis reloads the lobby even when its path is unchanged on Host/Join.
    // Cached presentation entities belong to the old registry after that reload.
    if (m_created && !m_view.IsReady())
        m_created = false;
    if (sceneReady && !m_created)
    {
        if (auto *director = FindMatchDirector())
        {
            MatchAssets assigned;
            if (!director->ReadAssets(assigned))
                return false;
            m_assets = std::move(assigned);
            ApplyTuning(m_game.state);
        }
        m_created = m_view.Create();
        if (!m_created)
            return false;
        RestoreConnectionFields();
        if (!m_practice)
            ReadTeamSpawns(m_game.state);
        m_view.Controller()->SetFixedStep([this](float _step) {
            if (m_practice)
                PracticeTick(_step);
        });
        auto &tool = *m_view.BuildTool();
        tool.scrollRequested.Connect([this](int _direction) { Send(ConstructionRequests::scroll, _direction); });
        tool.rotationRequested.Connect([this](int _direction) { Send(ConstructionRequests::rotate, _direction); });
        tool.placementRequested.Connect([this] { Send(ConstructionRequests::place); });
        WireWorld();
        if (m_pendingPractice >= 0)
        {
            bool build = m_pendingPractice != 0;
            m_pendingPractice = -1;
            StartPractice(build);
        }
        if (!m_localStartupHandled)
        {
            m_localStartupHandled = true;
            if (m_demo || std::getenv("RTM_LOCAL"))
                StartPractice();
        }
    }
    return true;
}

void Runtime::Update(float _dt)
{
    if (!m_initialized)
    {
        m_initialized = Initialize();
        if (!m_initialized)
            return;
    }
    _dt = Clamp(_dt, 0.f, .1f);
    m_clock += _dt;
    UpdateSession();
    if (!PrepareScene())
        return;
    if (m_validating && m_clock > .5f)
    {
        ValidateWorld();
        m_validating = false;
    }
    auto &input = m_app.scene.GetInputManager();
    const auto id = m_practice ? 1 : m_game.net.GetLocalClientId();
    auto &state = m_game.state;
    // Canis may have already used Escape or Enter to blur the field this frame.
    const bool inputFieldHandledKey = m_hadInputFocus || m_view.FocusedInput();
    UpdateMenus(inputFieldHandledKey);
    m_hadInputFocus = m_view.FocusedInput();
    const bool editing = inputFieldHandledKey || m_hadInputFocus;
    // Cancel/navigation above must remain live while scenes are pending.
    if (m_app.scene.GetPath() != m_loadedPath || !m_created)
        return;
    if (m_practice && !editing)
    {
        if (input.JustPressedKey(Key::F7))
            StartPractice();
        if (input.JustPressedKey(Key::F9))
            StartPractice(true);
        if (!m_menu && state.players.count(1))
        {
            if (input.JustPressedKey(Key::F2))
                CyclePracticeWeapon(-1);
            if (input.JustPressedKey(Key::F3))
                CyclePracticeWeapon(1);
        }
    }
    if (!m_created)
        return;
    if (!editing)
    {
        if (input.JustPressedKey(Key::F5))
            ToggleReady(id);
        if (input.JustPressedKey(Key::F6))
            Send("start");
        if (input.JustPressedKey(Key::F8))
            Send("return");
    }
    UpdatePlayer(id, _dt);
    m_game.Update(_dt);
    DrawScreen(id, _dt);
}
