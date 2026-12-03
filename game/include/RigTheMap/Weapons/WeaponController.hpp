#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>
#include <RigTheMap/Weapons/Weapons.hpp>
#include <RigTheMap/Weapons/WeaponMotion.hpp>
#include <array>
#include <cstdint>

namespace Canis
{
class App;
}

namespace RigTheMap
{
struct Player;
struct WeaponSetup;

class WeaponController : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::WeaponController";
    CANIS_EDITOR_EXPORT float recoilDuration = .14f;

    Canis::Entity Muzzle(int _slot) const;
    void Recoil();
    void BeginSwing(float _cooldown);
    void Show(const Player *_player, const WeaponSetup *_weapon, const Canis::Transform &_camera,
              bool _visible, float _deltaTime);

  private:
    std::array<Canis::Entity, weapons.size()> m_viewmodels{};
    Canis::Entity m_visibleModel = nullptr;
    HammerSwingController m_hammerSwing;
    float m_animationTime = 0;
    std::uint32_t m_observedPlayer = 0;
    int m_previousWeapon = -1;
    int m_previousAmmo = -1;
    float m_previousReload = 0;
    bool m_tracedViewmodel = false;

    void ObserveInventory(const Player *_player, const WeaponSetup *_weapon);
    void PoseModel(const Player &_player, const WeaponSetup &_weapon, const Canis::Transform &_camera);
    float RecoilFraction() const;
};

void RegisterWeaponControllerScript(Canis::App &_app);
void UnRegisterWeaponControllerScript(Canis::App &_app);
} // namespace RigTheMap
