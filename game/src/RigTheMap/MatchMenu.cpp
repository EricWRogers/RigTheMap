#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <RigTheMap/MatchMenu.hpp>
#include <RigTheMap/MenuPage.hpp>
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
    REGISTER_PROPERTY(menuConfig, RigTheMap::MatchMenu, utility);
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

MenuSelection MatchMenu::ConsumeAction() const
{
    auto active = m_page;
    auto *page = active ? active.GetScript<MenuPage>() : nullptr;
    return page ? page->Consume() : MenuSelection{};
}

Entity MatchMenu::PageFor(MenuScreen _screen) const
{
    switch (_screen)
    {
    case MenuScreen::MainMenu: return main;
    case MenuScreen::Settings: return settings;
    case MenuScreen::LevelSelect: return levelSelect;
    case MenuScreen::Lobby: return lobby;
    default: return utility;
    }
}

void MatchMenu::Show(const Simulation &_match, const MenuFrame &_frame, bool _visible)
{
    const bool showScores = !_visible && entity.scene.GetInputManager().GetKey(Key::TAB);
    entity.SetActive(_visible || showScores);
    m_page = _visible ? PageFor(_frame.screen) : Entity(nullptr);
    for (auto page : {main, settings, levelSelect, lobby, utility})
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
