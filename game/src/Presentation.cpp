#include "PresentationSupport.hpp"

#include <Canis/Debug.hpp>
#include <Canis/Window.hpp>
#include <Effects/CombatFeedback.hpp>
#include <Construction/ConstructionView.hpp>
#include <UI/MatchMenu.hpp>
#include <UI/PlayerFeedback.hpp>
#include <Player/PlayerMotion.hpp>
#include <Player/PlayerRig.hpp>
#include <Presentation.hpp>
#include <Simulation.hpp>
#include <Weapons/WeaponController.hpp>
#include <WorldActors.hpp>
#include <SuperPupUtilities/Helper/Health.hpp>
#include <SuperPupUtilities/Helper/Timer.hpp>
#include <SuperPupUtilities/Managers/TimerManager.hpp>
#include <sstream>

using namespace Canis;

bool Presentation::Create()
{
    m_localPlayer.Clear();
    m_localPlayer = {};
    m_camera = nullptr;
    m_previousCountdown = 0;
    auto &scene = m_app.scene;
    for (auto handle : scene.GetRegistry().view<Camera>())
        scene.GetRegistry().get<Camera>(handle).primary = false;

    m_rigRoot = SpawnPrefab(scene, m_assets.player);
    m_hudRoot = SpawnPrefab(scene, m_assets.hud);
    m_menuRoot = SpawnPrefab(scene, m_assets.menu);
    const auto *rig = m_rigRoot ? m_rigRoot.GetScript<PlayerRig>() : nullptr;
    auto *combat = m_rigRoot ? m_rigRoot.GetScript<CombatFeedback>() : nullptr;
    if (!rig || !rig->camera || !combat || !Controller() || !BuildTool() ||
        !m_rigRoot.GetScript<WeaponController>() || !m_rigRoot.GetScript<WorldActors>() ||
        !m_rigRoot.GetScript<ConstructionView>() ||
        !m_rigRoot.TryGetComponent<SuperPupUtilities::Helper::Timer>())
    {
        Debug::Error("The player prefab needs its camera, gameplay scripts and recoil timer");
        return false;
    }
    if (!Fields() || !m_menuRoot.GetScript<MatchMenu>() ||
        !m_hudRoot || !m_hudRoot.GetScript<GameHud>() || !m_hudRoot.GetScript<PlayerFeedback>() ||
        !m_hudRoot.TryGetComponent<SuperPupUtilities::Helper::Health>() ||
        !m_hudRoot.TryGetComponent<SuperPupUtilities::Helper::Timer>())
    {
        Debug::Error("The menu and HUD prefabs need their scripts, connection fields, HUD health and damage timer");
        return false;
    }

    m_camera = rig->camera;
    scene.ForceReady(*m_hudRoot.TryGet());
    scene.ForceReady(*m_rigRoot.TryGet());
    if (!scene.GetSystem<SuperPupUtilities::Managers::TimerManager>())
        scene.CreateSystem<SuperPupUtilities::Managers::TimerManager>();

    // HUD and player are instantiated separately. Connect their runtime instances here.
    const auto hud = m_hudRoot.GetScriptHandle<GameHud>();
    combat->hitConfirmed.Connect(hud, &GameHud::ConfirmHit);
    const auto playerFeedback = m_hudRoot.GetScriptHandle<PlayerFeedback>();
    m_localPlayer.ready.Connect(playerFeedback, &PlayerFeedback::OnLocalPlayerReady);
    m_localPlayer.lost.Connect(playerFeedback, &PlayerFeedback::OnLocalPlayerLost);
    return true;
}

const Entity *Presentation::FocusedInput() const
{
    auto &registry = m_app.scene.GetRegistry();
    for (const auto [handle, field] : registry.view<UIInputField>().each())
        if (field.focused)
            return field.entity;
    return nullptr;
}

void Presentation::ActivateMenu(std::string_view _row, std::string_view _direction)
{
    if (auto *menu = m_menuRoot ? m_menuRoot.GetScript<MatchMenu>() : nullptr)
        menu->Activate(_row, _direction);
}

void Presentation::Draw(const Simulation &_match, uint32_t _local, const MenuFrame &_menu, bool _showMenu,
                        Vector2 _look, float _deltaTime, PlayerMotion *_motion, bool _guest,
                        std::uint64_t _placementGeneration, std::optional<Vector3> _predictedFeet, std::optional<Vector3> _latestCameraFeet)
{
    if (!IsReady())
        return;

    const auto local = _match.players.find(_local);
    const Player *player = local != _match.players.end() ? &local->second : nullptr;
    m_localPlayer.Bind(player ? _local : 0, m_rigRoot);
    const bool visible = !_showMenu;
    const float dt = Clamp(_deltaTime, 0.f, .1f);
    auto &rig = *m_rigRoot.GetScript<PlayerRig>();
    auto &weapon = *m_rigRoot.GetScript<WeaponController>();
    auto &window = m_app.scene.GetWindow();
    const bool fitWidth = window.GetScreenWidth() / 1280.f < window.GetScreenHeight() / 720.f;
    for (auto root : {m_hudRoot, m_menuRoot})
    {
        auto &canvas = root.GetComponent<Canvas>();
        if (canvas.scaleMode != CanvasScaleMode::SCALE_TO_FIT_SCREEN)
            canvas.scaleMode = fitWidth ? CanvasScaleMode::SCALE_WITH_SCREEN_WIDTH
                                        : CanvasScaleMode::SCALE_WITH_SCREEN_HEIGHT;
    }

    if (_motion)
        _motion->Advance(dt);
    Vector3 feet{0};
    if (player)
        feet = _motion && _guest ? _motion->Sample(*player, _match.phase, _match.round).position : player->position;
    if (_latestCameraFeet)
        feet = *_latestCameraFeet;
    else if (_predictedFeet)
        feet = *_predictedFeet;
    rig.Aim(player || _latestCameraFeet ? &feet : nullptr, _look);
    if (player && _motion && _guest && IsPresentationTracing())
    {
        std::ostringstream trace;
        trace << "{\"event\":\"camera_position\",\"position\":[" << feet.x << ',' << feet.y << ',' << feet.z
              << "],\"grounded\":" << (player->grounded ? "true" : "false")
              << ",\"predicted\":" << (_predictedFeet ? "true" : "false")
              << ",\"using_latest_movement\":" << (_latestCameraFeet ? "true" : "false")
              << ",\"confirmed\":[" << player->position.x << ',' << player->position.y << ','
              << player->position.z << "]}";
        TracePresentation(trace.str());
    }
    weapon.Show(player, player ? &m_assets.weaponLoadout[player->selected] : nullptr,
                m_camera.GetComponent<Transform>(), visible, dt);
    auto &actors = *m_rigRoot.GetScript<WorldActors>();
    actors.Show(_match, m_assets, _local, dt, _motion);
    m_rigRoot.GetScript<CombatFeedback>()->Show(_match, m_assets, player, actors, weapon, dt);
    std::optional<Player> builder;
    if (visible && player && _match.phase == Phase::Build)
    {
        builder = *player;
        builder->position = feet;
    }
    m_rigRoot.GetScript<ConstructionView>()->Show(_match, m_assets, builder ? &*builder : nullptr, _look,
        _placementGeneration, _local, _guest ? NetworkReplicaRole::Guest : NetworkReplicaRole::Authority);
    m_hudRoot.GetScript<PlayerFeedback>()->Show(player, visible);

    const int countdown = _match.phase == Phase::Build ? int(Ceil(_match.remaining)) : 0;
    if (countdown != m_previousCountdown && countdown >= 1 && countdown <= 3)
        PlayCue("build-countdown", m_assets.countdownSound);
    m_previousCountdown = countdown;
    const auto *tool = BuildTool();
    const auto &notice = !_menu.notice.empty() || !tool ? _menu.notice : tool->Notice();
    m_hudRoot.GetScript<GameHud>()->Show(_match, player, notice, visible);
    m_menuRoot.GetScript<MatchMenu>()->Show(_match, _menu, _showMenu);
}
