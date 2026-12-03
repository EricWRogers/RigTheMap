#include <Canis/AssetManager.hpp>
#include <Canis/Components.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <RigTheMap/UI/GameHud.hpp>
#include <RigTheMap/Simulation.hpp>
#include <iomanip>
#include <sstream>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::GameHud
template<> void Canis::EditorExports<RigTheMap::GameHud>::Register(Canis::ScriptConf& hudConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, healthFill);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, healthLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, livesLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, ammoPanel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, ammoFill);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, ammoLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, weaponLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, reloadLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, buildLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, roundLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, noticeLabel);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, reticle);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, hitMarker);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, defaultReticle);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, sharkReticle);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, shotgunReticle);
    REGISTER_PROPERTY(hudConfig, RigTheMap::GameHud, reloadReticle);
    RegisterSignalAction(hudConfig, "OnHealthChanged", static_cast<void(RigTheMap::GameHud::*)(const SuperPupUtilities::Helper::HealthChangedObject&)>(&RigTheMap::GameHud::OnHealthChanged));
}
// CANIS EDITOR EXPORTS END RigTheMap::GameHud
namespace RigTheMap
{
namespace
{
ScriptConf hudConfig;

void Label(Entity _entity, const std::string &_value)
{
    if (auto *text = _entity.TryGetComponent<Text>())
        text->SetText(_value);
}
} // namespace

void GameHud::Ready()
{
    if (healthFill)
        m_healthWidth = healthFill.GetComponent<RectLayout>().size.x;
    if (ammoFill)
        m_ammoWidth = ammoFill.GetComponent<RectLayout>().size.x;
}

void GameHud::Update(float _deltaTime)
{
    m_hitTime = Max(0.f, m_hitTime - _deltaTime);
    if (hitMarker && m_hitTime == 0)
        hitMarker.SetActive(false);
}

void GameHud::SetFill(Entity _fill, float _width, float _fraction, Color _color)
{
    if (!_fill)
        return;
    _fill.GetComponent<RectLayout>().size.x = _width * Clamp(_fraction, 0.f, 1.f);
    _fill.GetComponent<Sprite2D>().color = _color;
    _fill.SetActive(_fraction > 0);
}

void GameHud::ConfirmHit(const bool &_elimination)
{
    if (!hitMarker)
        return;
    auto &canvas = hitMarker.GetComponent<RectLayout>();
    canvas.opacity = _elimination ? 1.f : .8f;
    hitMarker.SetActive(true);
    m_hitTime = .12f;
}

void GameHud::OnHealthChanged(const SuperPupUtilities::Helper::HealthChangedObject &_change)
{
    const float health =
        Clamp(_change.maxHealth > 0 ? _change.currentHealth / _change.maxHealth : 0.f, 0.f, 1.f);
    Color healthColor;
    Lerp(healthColor, Color(.84f, .15f, .19f, .83f), Color(.29f, .83f, .43f, .75f),
                health);
    SetFill(healthFill, m_healthWidth, health, healthColor);
}

void GameHud::Show(const Simulation &_match, const Player *_player, const std::string &_notice, bool _visible)
{
    entity.SetActive(_visible);
    if (!_visible)
        return;

    const bool building = _match.phase == Phase::Build;
    Label(roundLabel, (building ? "BUILD  " : "ROUND  ") +
                          std::to_string(building ? int(Ceil(_match.remaining)) : _match.round) +
                          (building ? "s" : "") + "     BLUE " + std::to_string(_match.wins[0]) +
                          "   GREEN " + std::to_string(_match.wins[1]));
    Label(noticeLabel, !_player ? "Match in progress. You can join from the next lobby."
                       : _player->health <= 0 && _player->lives > 0
                           ? "Respawning in " + std::to_string(int(Ceil(_player->respawn)))
                       : _player->health <= 0 ? "Out of lives"
                                              : _notice);
    if (!_player)
        return;

    const auto &player = *_player;
    const auto &weapon = _match.weaponRules[player.selected];
    Label(healthLabel, "");
    Label(livesLabel, "Lives: " + std::to_string(player.lives));
    Label(weaponLabel, "");
    Label(buildLabel, building ? "Building: " + std::string(buildings[player.building].name) +
                                     "\nBuildings Remaining: " + std::to_string(player.builds) + " / " +
                                     std::to_string(_match.config.builds)
                               : "");
    if (ammoPanel)
        ammoPanel.SetActive(!building && weapon.magazine > 0);
    const float ammo = weapon.magazine > 0 ? float(player.weapon.ammo) / float(weapon.magazine) : 0;
    const auto ammoColor = ammo == 0     ? Color(1, 0, 0, 1)
                           : ammo <= .3f ? Color(1, .39f, 0, 1)
                                         : Color(1);
    SetFill(ammoFill, m_ammoWidth, ammo, Color(.075f, .71f, .91f, .75f));
    if (ammoLabel)
        ammoLabel.GetComponent<Text>().color = ammoColor;
    Label(ammoLabel, std::to_string(player.weapon.ammo) + " / " + std::to_string(weapon.magazine));
    Label(reloadLabel, !building && player.weapon.reload > 0 ? "RELOADING" : "");

    const auto &nextReticle = player.weapon.reload > 0 ? reloadReticle
                              : player.selected == 1   ? sharkReticle
                              : player.selected == 3   ? shotgunReticle
                                                       : defaultReticle;
    if (reticle && (m_reticle.uuid != nextReticle.uuid || m_reticle.path != nextReticle.path))
    {
        m_reticle = nextReticle;
        const auto path = AssetManager::ResolvePath(m_reticle);
        if (!path.empty())
            reticle.GetComponent<Sprite2D>().textureHandle =
                AssetManager::GetTextureHandle(path);
    }
}

void RegisterGameHudScript(App &_app)
{
    Canis::EditorExports<RigTheMap::GameHud>::Register(hudConfig);
    DEFAULT_CONFIG(hudConfig, GameHud);
    hudConfig.DEFAULT_DRAW_INSPECTOR(GameHud);
    _app.RegisterScript(hudConfig);
}

DEFAULT_UNREGISTER_SCRIPT(hudConfig, GameHud)

} // namespace RigTheMap
