#pragma once

#include <Canis/Components.hpp>

#include <Canis/Signal.hpp>

#include <functional>
#include <string>
#include <vector>

namespace SuperPupUtilities
{
    class Bullet : public Canis::ScriptableEntity
    {
    public:
        using HitCallback = std::function<void(Canis::Entity&, int)>;

        static constexpr const char* ScriptName = "SuperPupUtilities::Bullet";

        CANIS_EDITOR_EXPORT int damage = 1;
        CANIS_EDITOR_EXPORT float speed = 40.0f;
        CANIS_EDITOR_EXPORT float lifeTime = 10.0f;
        CANIS_EDITOR_EXPORT float gravity = 0.0f;
        CANIS_EDITOR_EXPORT bool destroyOnImpact = true;
        CANIS_EDITOR_EXPORT bool destroyEntityWhenDone = false;
        CANIS_EDITOR_EXPORT bool autoLaunch = false;
        CANIS_EDITOR_EXPORT Canis::Mask collisionMask = Canis::Rigidbody::DefaultMask;
        CANIS_EDITOR_EXPORT float hitImpulse = 0.0f;
        CANIS_EDITOR_EXPORT Canis::SceneAssetHandle impactPrefab = {};
        CANIS_EDITOR_EXPORT float explosionRadius = 0.0f;
        CANIS_EDITOR_EXPORT std::vector<Canis::TagId> targetTags = {};

        explicit Bullet(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}

        void Create() override;
        void Ready() override;
        void Destroy() override;
        void Update(float _dt) override;

        void Launch();
        void Launch(const Canis::Vector3& _position, const Canis::Vector3& _rotation);
        void Launch(const Canis::Vector3& _position, const Canis::Quaternion& _rotation);
        void DestroyBullet();
        bool IsLaunched() const;
        void SetOwner(Canis::Entity* _owner);
        void SetHitCallback(HitCallback _callback);

    private:
        bool m_launched = false;
        float m_timeRemaining = 0.0f;
        Canis::Vector3 m_lastPosition = Canis::Vector3(0.0f);
        Canis::Entity m_owner = nullptr;
        HitCallback m_hitCallback = {};

        void ResetLifetime();
        void Move(float _dt);
        void CollisionCheck(const Canis::Vector3& _start, const Canis::Vector3& _end);
        void SpawnImpactEffect(const Canis::Vector3& _position);
        void ApplyExplosionDamage(const Canis::Vector3& _position, Canis::Entity* _directHit);
        bool IsValidTarget(const Canis::Entity& _entity) const;
    };

    void RegisterBulletScript(Canis::App& _app);
    void UnRegisterBulletScript(Canis::App& _app);
}
