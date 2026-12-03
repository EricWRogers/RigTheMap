#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/Weapons/WeaponMotion.hpp>
#include <RigTheMap/Weapons/Weapons.hpp>

namespace Canis { class App; }

namespace RigTheMap
{
struct WeaponSetup;
struct Player;

class AvatarWeapon : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::AvatarWeapon";

    CANIS_EDITOR_EXPORT Canis::Entity weaponMount = nullptr;
    CANIS_EDITOR_EXPORT Canis::Vector3 readyOffset{.015f, -.025f, -.13f};

    void Equip(int _slot, const WeaponSetup &_weapon);
    void BeginSwing(float _cooldown);
    float SwingAge() const;
    Canis::Quaternion Pose(const Player &_player, float _pitch, Canis::Vector3 _shoulder, float _deltaTime);
    Canis::Entity Grip(bool _left) const;
    Canis::Entity Muzzle(int _slot) const;

  private:
    std::array<Canis::Entity, weapons.size()> m_models{};
    Canis::Entity m_equipped = nullptr;
    int m_slot = -1;
    HammerSwingController m_swing;
};

void RegisterAvatarWeaponScript(Canis::App &_app);
void UnRegisterAvatarWeaponScript(Canis::App &_app);
} // namespace RigTheMap
