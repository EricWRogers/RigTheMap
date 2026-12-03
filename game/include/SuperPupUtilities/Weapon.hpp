#pragma once

#include <SuperPupUtilities/I_Weapon.hpp>

namespace SuperPupUtilities
{
    class Weapon : public Canis::ScriptableEntity, public I_Weapon
    {
    public:
        std::string weaponName = "Weapon";
        Canis::SceneAssetHandle projectilePrefab = {};
        std::string viewModelPath = "";
        std::string viewMaterialPath = "";
        Canis::Vector3 muzzleOffset = Canis::Vector3(0.0f, 0.0f, -0.34f);
        int damage = 1;
        int ammo = 0;
        int maxAmmo = 100;
        float fireCooldown = 0.25f;
        float projectileSpeed = 72.0f;
        float range = 80.0f;
        float hitImpulse = 0.0f;
        float kickDegrees = 10.0f;
        float kickDistance = 0.05f;
        bool automatic = false;
        bool infiniteAmmo = false;
        bool unlocked = false;

        explicit Weapon(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}

        void Update(float _dt) override;
        std::string GetName() override;
        bool TryFire(const WeaponFireContext& _context) override;
        bool IsAutomatic() const override;
        bool IsUnlocked() const override;
        void Unlock(int _ammo) override;
        int GetAmmo() const override;
        float GetKickDegrees() const override;
        float GetKickDistance() const override;
        float GetRange() const override;
        const std::string& GetViewModelPath() const override;
        const std::string& GetViewMaterialPath() const override;
        const Canis::Vector3& GetMuzzleOffset() const override;

    private:
        float m_cooldownRemaining = 0.0f;
    };
}
