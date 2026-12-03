#include "../PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Weapons/AvatarWeapon.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Player/Player.hpp>
#include <RigTheMap/Weapons/WeaponVisual.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::AvatarWeapon
template<> void Canis::EditorExports<RigTheMap::AvatarWeapon>::Register(Canis::ScriptConf& avatarWeaponConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(avatarWeaponConfig, RigTheMap::AvatarWeapon, weaponMount);
    REGISTER_PROPERTY(avatarWeaponConfig, RigTheMap::AvatarWeapon, readyOffset);
}
// CANIS EDITOR EXPORTS END RigTheMap::AvatarWeapon
namespace RigTheMap
{
namespace
{
ScriptConf avatarWeaponConfig;
}

void AvatarWeapon::Equip(int _slot, const WeaponSetup &_weapon)
{
    if (!weaponMount)
        return;
    auto &model = m_models[_slot];
    if (!model)
    {
        model = SpawnPrefab(entity.scene, _weapon.viewmodel);
        if (!model)
            return;
        auto &transform = model.GetComponent<Transform>();
        transform.SetParent(weaponMount.TryGet(), false);
        if (const auto *visual = model.GetScript<WeaponVisual>())
            transform.scale *= visual->worldScale;
    }
    if (m_equipped != model)
    {
        if (m_equipped)
            m_equipped.SetActive(false);
        m_equipped = model;
        m_slot = _slot;
        m_swing.Reset();
        model.SetActive(true);
        if (IsPresentationTracing())
            TracePresentation("{\"event\":\"avatar_weapon\",\"slot\":" + std::to_string(_slot) + "}");
    }
}

void AvatarWeapon::BeginSwing(float _cooldown)
{
    m_swing.Reset();
    m_swing.Start();
    m_swing.Update(Clamp(hammerCycleSeconds - _cooldown, 0.f, hammerCycleSeconds));
}

float AvatarWeapon::SwingAge() const
{
    return m_swing.Active() ? m_swing.AgeSeconds() : 0.f;
}

Quaternion AvatarWeapon::Pose(const Player &_player, float _pitch, Vector3 _shoulder, float _deltaTime)
{
    const auto *visual = m_equipped ? m_equipped.GetScript<WeaponVisual>() : nullptr;
    if (!weaponMount || !visual)
        return {1, 0, 0, 0};

    const auto aim = AngleAxis(_pitch * visual->worldPitchWeight, {1, 0, 0});
    auto strike = Quaternion(1, 0, 0, 0);
    auto reach = readyOffset + visual->worldGripOffset;
    if (_player.selected == 2)
    {
        m_swing.Update(_deltaTime);
        const auto sample = m_swing.Pose();
        const auto &q = sample.localRotation;
        strike = Quaternion(q.w, q.x, q.y, q.z);
        reach += Vector3(sample.localPosition.x, sample.localPosition.y, sample.localPosition.z) * .22f;
    }

    auto &mount = weaponMount.GetComponent<Transform>();
    const auto gripRotation = aim * strike * visual->worldHoldRotation;
    mount.rotation = gripRotation * AngleAxis(visual->holdPitch, {1, 0, 0});
    mount.position = _shoulder + aim * reach;
    if (visual->rightGrip)
    {
        const auto &weapon = m_equipped.GetComponent<Transform>();
        const auto &target = visual->rightGrip.GetComponent<Transform>();
        const auto grip = weapon.GetLocalMatrix() * Vector4(target.position, 1);
        mount.position -= mount.rotation * (mount.scale * Vector3(grip));
    }
    return gripRotation;
}

Entity AvatarWeapon::Grip(bool _left) const
{
    const auto *visual = m_equipped ? m_equipped.GetScript<WeaponVisual>() : nullptr;
    if (!visual)
        return nullptr;
    return _left ? visual->leftGrip : visual->rightGrip;
}

Entity AvatarWeapon::Muzzle(int _slot) const
{
    if (_slot != m_slot || !m_equipped || !m_equipped.IsActive())
        return nullptr;
    const auto *visual = m_equipped.GetScript<WeaponVisual>();
    return visual ? visual->muzzle : Entity(nullptr);
}

void RegisterAvatarWeaponScript(App &_app)
{
    Canis::EditorExports<RigTheMap::AvatarWeapon>::Register(avatarWeaponConfig);
    DEFAULT_CONFIG(avatarWeaponConfig, AvatarWeapon);
    avatarWeaponConfig.DEFAULT_DRAW_INSPECTOR(AvatarWeapon);
    _app.RegisterScript(avatarWeaponConfig);
}

DEFAULT_UNREGISTER_SCRIPT(avatarWeaponConfig, AvatarWeapon)
} // namespace RigTheMap
