#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <RigTheMap/UI/MatchMenu.hpp>
#include <RigTheMap/UI/MenuPage.hpp>
#include <RigTheMap/Simulation.hpp>
#include <iomanip>
#include <sstream>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::MatchMenu
template<> void Canis::EditorExports<RigTheMap::MatchMenu>::Register(Canis::ScriptConf& menuConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, main);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, settings);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, levelSelect);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, lobby);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, createGame);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, joinGame);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, hostLan);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, joinLan);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, hostRelay);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, joinRelay);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, pause);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, hostPause);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, results);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, hostResults);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, practiceResults);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, scoreboard);
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, scores);
}
// CANIS EDITOR EXPORTS END RigTheMap::MatchMenu
namespace RigTheMap
{
namespace
{
ScriptConf menuConfig;
}

void MatchMenu::Activate(std::string_view _row, std::string_view _direction)
{
    if (auto *page = m_page ? m_page.GetScript<MenuPage>() : nullptr)
        page->Activate(_row, _direction);
}

Entity MatchMenu::PageFor(const MenuFrame &_frame) const
{
    switch (_frame.screen)
    {
    case MenuScreen::MainMenu: return main;
    case MenuScreen::Settings: return settings;
    case MenuScreen::LevelSelect: return levelSelect;
    case MenuScreen::Lobby: return lobby;
    case MenuScreen::Multiplayer: return _frame.joining ? joinGame : createGame;
    case MenuScreen::Connect:
        switch (_frame.connectionMode)
        {
        case 0: return hostLan;
        case 1: return joinLan;
        case 2: return hostRelay;
        case 3: return joinRelay;
        }
        return nullptr;
    case MenuScreen::Pause: return _frame.hosting && !_frame.practice ? hostPause : pause;
    case MenuScreen::Results: return _frame.practice ? practiceResults : _frame.hosting ? hostResults : results;
    default: return nullptr;
    }
}

void MatchMenu::Show(const Simulation &_match, const MenuFrame &_frame, bool _visible)
{
    const bool showScores = !_visible && entity.scene.GetInputManager().GetKey(Key::TAB);
    entity.SetActive(_visible || showScores);
    m_page = _visible ? PageFor(_frame) : Entity(nullptr);
    for (auto page : {main, settings, levelSelect, lobby, createGame, joinGame, hostLan, joinLan, hostRelay,
                      joinRelay, pause, hostPause, results, hostResults, practiceResults})
        if (page)
            page.SetActive(page == m_page);
    if (scoreboard)
        scoreboard.SetActive(showScores);
    if (auto *page = m_page ? m_page.GetScript<MenuPage>() : nullptr)
        page->Show(_frame);
    if (showScores)
        ShowScores(_match);
}

void MatchMenu::ShowScores(const Simulation &_match)
{
    std::ostringstream board;
    board << "PLAYER             TEAM    K    D    LIVES\n";
    for (const auto &[id, player] : _match.players)
        board << std::left << std::setw(19) << player.name.substr(0, 18) << std::setw(8)
              << (player.team == 0 ? "BLUE" : "GREEN") << std::setw(5) << player.kills << std::setw(5)
              << player.deaths << player.lives << '\n';
    if (scores)
        scores.GetComponent<Text>().SetText(board.str());
}

void RegisterMatchMenuScript(App &_app)
{
    Canis::EditorExports<RigTheMap::MatchMenu>::Register(menuConfig);
    DEFAULT_CONFIG(menuConfig, MatchMenu);
    menuConfig.DEFAULT_DRAW_INSPECTOR(MatchMenu);
    _app.RegisterScript(menuConfig);
}

DEFAULT_UNREGISTER_SCRIPT(menuConfig, MatchMenu)
} // namespace RigTheMap
