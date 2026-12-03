#include "../PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Simulation.hpp>
#include <sstream>
#include <RigTheMap/Weapons/WeaponController.hpp>
#include <RigTheMap/Weapons/WeaponVisual.hpp>
#include <SuperPupUtilities/Helper/Timer.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::WeaponController
template<> void Canis::EditorExports<RigTheMap::WeaponController>::Register(Canis::ScriptConf& weaponControllerConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(weaponControllerConfig, RigTheMap::WeaponController, recoilDuration);
}
// CANIS EDITOR EXPORTS END RigTheMap::WeaponController
namespace RigTheMap
{
namespace
{
ScriptConf weaponControllerConfig;
}

void WeaponController::Recoil()
{
    if (recoilDuration > 0)
        if (auto *timer = entity.TryGetComponent<SuperPupUtilities::Helper::Timer>())
            timer->Start(recoilDuration, false);
}

float WeaponController::RecoilFraction() const
{
    const auto *timer = entity.TryGetComponent<SuperPupUtilities::Helper::Timer>();
    return timer && recoilDuration > 0 ? Clamp(timer->timeLeft / recoilDuration, 0.f, 1.f) : 0.f;
}

void WeaponController::BeginSwing(float _cooldown)
{
    m_hammerSwing.Reset();
    m_hammerSwing.Start();
    m_hammerSwing.Update(Clamp(hammerCycleSeconds - _cooldown, 0.f, hammerCycleSeconds));
}

void WeaponController::ObserveInventory(const Player *_player, const WeaponSetup *_weapon)
{
    if (!_player)
    {
        m_observedPlayer = 0;
        m_previousWeapon = -1;
        return;
    }

    const auto &player = *_player;
    const bool unchanged = m_observedPlayer == player.id && m_previousWeapon == player.selected;
    if (unchanged && player.selected == 5 && player.weapon.ammo < m_previousAmmo)
    {
        Recoil();
        PlayCue("place", _weapon->fireSound);
    }
    if (unchanged && player.selected != 5 && player.weapon.reload > 0 && m_previousReload <= 0)
        PlayCue("reload", _weapon->reloadSound);
    m_observedPlayer = player.id;
    m_previousWeapon = player.selected;
    m_previousAmmo = player.weapon.ammo;
    m_previousReload = player.weapon.reload;
}

void WeaponController::Show(const Player *_player, const WeaponSetup *_weapon, const Transform &_camera,
                            bool _visible, float _deltaTime)
{
    ObserveInventory(_player, _weapon);
    m_animationTime += _deltaTime;
    if (!_visible || !_player || _player->health <= 0 || _player->selected != 2)
        m_hammerSwing.Reset();
    else
        m_hammerSwing.Update(_deltaTime);
    if (m_visibleModel)
        m_visibleModel.SetActive(false);
    m_visibleModel = nullptr;
    if (!_visible || !_player || _player->health <= 0)
        return;

    auto &model = m_viewmodels[_player->selected];
    if (!model)
        model = SpawnPrefab(entity.scene, _weapon->viewmodel);
    if (!model)
        return;

    m_visibleModel = model;
    model.SetActive(true);
    PoseModel(*_player, *_weapon, _camera);
    if (!m_tracedViewmodel)
    {
        TracePresentation("{\"event\":\"viewmodel\",\"active\":true}");
        m_tracedViewmodel = true;
    }
}

Entity WeaponController::Muzzle(int _slot) const
{
    if (_slot != m_previousWeapon || !m_visibleModel)
        return nullptr;
    const auto *visual = m_visibleModel.GetScript<WeaponVisual>();
    return visual ? visual->muzzle : Entity(nullptr);
}

void WeaponController::PoseModel(const Player &_player, const WeaponSetup &_weapon, const Transform &_camera)
{
    auto &t = m_visibleModel.GetComponent<Transform>();
    const auto *visual = m_visibleModel.GetScript<WeaponVisual>();
    const Vector3 grip = visual ? visual->firstPersonGrip : Vector3(.30f, -.33f, -.50f);
    const float holdPitch = visual ? visual->holdPitch : 0.f;
    const float recoil = RecoilFraction();
    float reload = _player.weapon.reload > 0
                       ? Sin(Min(1.f, _player.weapon.reload /
                                                    Max(.01f, _weapon.rules.reload)) *
                                  PI)
                       : 0;
    float moving = Abs(_player.input.forward) + Abs(_player.input.strafe) > 0 ? 1.f : 0.f;
    const auto offset =
        grip +
        Vector3(Sin(m_animationTime * 8) * .012f * moving,
                       Sin(m_animationTime * 16) * .012f * moving - reload * .18f, recoil * .12f);
    t.position = _camera.position + _camera.rotation * offset;
    t.rotation = _camera.rotation * AngleAxis(holdPitch + recoil * .13f - reload * .65f, {1, 0, 0});
    if (_player.selected == 2)
    {
        const auto pose = m_hammerSwing.Pose();
        const auto &q = pose.localRotation;
        const auto swingGrip = grip + Vector3(pose.localPosition.x, pose.localPosition.y,
                                                    pose.localPosition.z);
        t.rotation = _camera.rotation * Quaternion(q.w, q.x, q.y, q.z) *
                     AngleAxis(holdPitch, {1, 0, 0});
        t.position = _camera.position + _camera.rotation * swingGrip;
        if (IsPresentationTracing())
        {
            std::ostringstream motion;
            motion << "{\"event\":\"hammer_pose\",\"age\":" << m_hammerSwing.AgeSeconds()
                   << ",\"phase\":" << int(pose.phase) << ",\"impact\":" << pose.impactFactor
                   << ",\"grip\":[" << swingGrip.x << "," << swingGrip.y << "," << swingGrip.z << "]"
                   << ",\"rotation\":[" << t.rotation.w << "," << t.rotation.x << "," << t.rotation.y
                   << "," << t.rotation.z << "]}";
            TracePresentation(motion.str());
        }
    }
    if (IsPresentationTracing())
    {
        std::ostringstream pose;
        pose << "{\"event\":\"weapon_pose\",\"recoil\":" << recoil << ",\"reload\":" << _player.weapon.reload
             << ",\"rotation\":[" << t.rotation.x << "," << t.rotation.y << "," << t.rotation.z << ","
             << t.rotation.w << "]}";
        TracePresentation(pose.str());
    }
}

void RegisterWeaponControllerScript(App &_app)
{
    Canis::EditorExports<RigTheMap::WeaponController>::Register(weaponControllerConfig);
    DEFAULT_CONFIG(weaponControllerConfig, WeaponController);
    weaponControllerConfig.DEFAULT_DRAW_INSPECTOR(WeaponController);
    _app.RegisterScript(weaponControllerConfig);
}

DEFAULT_UNREGISTER_SCRIPT(weaponControllerConfig, WeaponController)
} // namespace RigTheMap
