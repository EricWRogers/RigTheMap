#pragma once

#include <Canis/Components.hpp>

#include <SuperPupUtilities/I_Item.hpp>

#include <functional>

namespace SuperPupUtilities
{
    struct WeaponFireContext
    {
        Canis::Entity& owner;
        Canis::Vector3 origin = Canis::Vector3(0.0f);
        Canis::Vector3 target = Canis::Vector3(0.0f, 0.0f, -1.0f);
        Canis::Mask collisionMask = Canis::Rigidbody::DefaultMask;
        std::function<void(Canis::Entity&, int)> damageTarget = {};
    };

    class I_Weapon : public I_Item
    {
    public:
        virtual ~I_Weapon() = default;
        virtual bool TryFire(const WeaponFireContext& _context) = 0;
        virtual bool IsAutomatic() const = 0;
        virtual bool IsUnlocked() const = 0;
        virtual void Unlock(int _ammo) = 0;
        virtual int GetAmmo() const = 0;
        virtual float GetKickDegrees() const = 0;
        virtual float GetKickDistance() const = 0;
        virtual float GetRange() const = 0;
        virtual const std::string& GetViewModelPath() const = 0;
        virtual const std::string& GetViewMaterialPath() const = 0;
        virtual const Canis::Vector3& GetMuzzleOffset() const = 0;
    };
}
