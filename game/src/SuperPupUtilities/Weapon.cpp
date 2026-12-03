#include <SuperPupUtilities/Weapon.hpp>

#include <SuperPupUtilities/Bullet.hpp>

#include <algorithm>

namespace SuperPupUtilities
{
    void Weapon::Update(float _dt)
    {
        m_cooldownRemaining = std::max(0.0f, m_cooldownRemaining - _dt);
    }

    std::string Weapon::GetName()
    {
        return weaponName;
    }

    bool Weapon::TryFire(const WeaponFireContext& _context)
    {
        if (!unlocked || m_cooldownRemaining > 0.0f || (!infiniteAmmo && ammo <= 0))
            return false;

        std::vector<Canis::Entity*> roots = entity.scene.Instantiate(projectilePrefab);
        if (roots.empty() || roots.front() == nullptr)
            return false;

        Canis::Entity* projectileEntity = roots.front();
        Bullet* projectile = projectileEntity->GetScript<Bullet>();
        if (projectile == nullptr)
        {
            projectileEntity->Destroy();
            return false;
        }

        projectile->damage = std::max(1, damage);
        projectile->speed = std::max(0.1f, projectileSpeed);
        projectile->lifeTime = std::max(0.1f, range) / projectile->speed;
        projectile->collisionMask = _context.collisionMask;
        projectile->hitImpulse = std::max(0.0f, hitImpulse);
        projectile->destroyEntityWhenDone = true;
        projectile->targetTags = { Canis::RegisterTag("Enemy") };
        projectile->SetOwner(&_context.owner);
        projectile->SetHitCallback(_context.damageTarget);

        Canis::Transform& transform = projectileEntity->GetComponent<Canis::Transform>();
        transform.position = _context.origin;
        transform.LookAt(_context.target);
        projectile->Launch();

        if (!infiniteAmmo)
            --ammo;
        m_cooldownRemaining = std::max(0.01f, fireCooldown);
        return true;
    }

    bool Weapon::IsAutomatic() const { return automatic; }
    bool Weapon::IsUnlocked() const { return unlocked; }

    void Weapon::Unlock(int _ammo)
    {
        unlocked = true;
        if (!infiniteAmmo)
            ammo = std::clamp(ammo + std::max(0, _ammo), 0, std::max(0, maxAmmo));
    }

    int Weapon::GetAmmo() const { return infiniteAmmo ? -1 : ammo; }
    float Weapon::GetKickDegrees() const { return kickDegrees; }
    float Weapon::GetKickDistance() const { return kickDistance; }
    float Weapon::GetRange() const { return range; }
    const std::string& Weapon::GetViewModelPath() const { return viewModelPath; }
    const std::string& Weapon::GetViewMaterialPath() const { return viewMaterialPath; }
    const Canis::Vector3& Weapon::GetMuzzleOffset() const { return muzzleOffset; }
}
