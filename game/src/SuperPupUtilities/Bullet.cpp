#include <SuperPupUtilities/Bullet.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_set>
#include <utility>

namespace SuperPupUtilities
{
    void Bullet::Create()
    {
        entity.GetComponent<Canis::Transform>();
    }

    void Bullet::Ready()
    {
        ResetLifetime();

        if (autoLaunch && entity.Active())
            Launch();
    }

    void Bullet::Destroy() {}

    void Bullet::Update(float _dt)
    {
        if (!m_launched || !entity.Active() || !entity.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 start = m_lastPosition;

        Move(_dt);

        const Canis::Vector3 end = transform.GetGlobalPosition();
        CollisionCheck(start, end);

        if (!entity.Active())
            return;

        m_lastPosition = end;
        m_timeRemaining -= _dt;

        if (m_timeRemaining <= 0.0f)
            DestroyBullet();
    }

    void Bullet::Launch()
    {
        if (!entity.HasComponent<Canis::Transform>())
            return;

        ResetLifetime();
        m_launched = true;
        m_lastPosition = entity.GetComponent<Canis::Transform>().GetGlobalPosition();
        entity.Active() = true;
    }

    void Bullet::Launch(const Canis::Vector3& _position, const Canis::Vector3& _rotation)
    {
        if (!entity.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        transform.position = _position;
        transform.rotation = _rotation;
        Launch();
    }

    void Bullet::Launch(const Canis::Vector3& _position, const Canis::Quaternion& _rotation)
    {
        if (!entity.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        transform.position = _position;
        transform.rotation = glm::normalize(_rotation);
        Launch();
    }

    void Bullet::DestroyBullet()
    {
        m_launched = false;
        ResetLifetime();

        if (destroyEntityWhenDone)
        {
            entity.Destroy();
            return;
        }

        entity.Active() = false;
    }

    bool Bullet::IsLaunched() const
    {
        return m_launched;
    }

    void Bullet::SetOwner(Canis::Entity* _owner)
    {
        m_owner = _owner;
    }

    void Bullet::SetHitCallback(HitCallback _callback)
    {
        m_hitCallback = std::move(_callback);
    }

    void Bullet::ResetLifetime()
    {
        m_timeRemaining = lifeTime;
    }

    void Bullet::Move(float _dt)
    {
        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        transform.position += transform.GetForward() * speed * _dt;
        transform.position += Canis::Vector3(0.0f, gravity * _dt, 0.0f);
    }

    void Bullet::CollisionCheck(const Canis::Vector3& _start, const Canis::Vector3& _end)
    {
        const Canis::Vector3 travel = _end - _start;
        const float distance = glm::length(travel);
        if (distance <= 0.0001f)
            return;

        const Canis::Vector3 direction = travel / distance;
        const std::vector<Canis::RaycastHit> hits = entity.scene.RaycastAll(
            _start,
            direction,
            distance,
            collisionMask);

        const Canis::RaycastHit* collision = nullptr;
        for (const Canis::RaycastHit& hit : hits)
        {
            if (hit.entity == nullptr || hit.entity == &entity || hit.entity == m_owner || !hit.entity->Active())
                continue;

            collision = &hit;
            break;
        }

        if (collision == nullptr)
            return;

        Canis::Entity& hitEntity = *collision->entity;
        const bool validTarget = IsValidTarget(hitEntity);
        if (validTarget && m_hitCallback)
            m_hitCallback(hitEntity, damage);

        SpawnImpactEffect(collision->point);
        ApplyExplosionDamage(collision->point, validTarget ? &hitEntity : nullptr);

        if (validTarget && hitImpulse > 0.0f && hitEntity.HasComponent<Canis::Rigidbody>())
        {
            hitEntity.GetComponent<Canis::Rigidbody>().AddForce(
                direction * hitImpulse,
                Canis::Rigidbody3DForceMode::IMPULSE);
        }

        if (destroyOnImpact)
            DestroyBullet();
    }

    void Bullet::SpawnImpactEffect(const Canis::Vector3& _position)
    {
        if (impactPrefab.Empty())
            return;

        std::vector<Canis::Entity*> roots = entity.scene.Instantiate(impactPrefab);
        for (Canis::Entity* root : roots)
        {
            if (root != nullptr && root->HasComponent<Canis::Transform>())
                root->GetComponent<Canis::Transform>().position = _position;
        }
    }

    void Bullet::ApplyExplosionDamage(const Canis::Vector3& _position, Canis::Entity* _directHit)
    {
        if (explosionRadius <= 0.0f || !m_hitCallback)
            return;

        std::unordered_set<Canis::Entity*> damaged = {};
        if (_directHit != nullptr)
            damaged.insert(_directHit);

        for (const Canis::TagId tag : targetTags)
        {
            for (Canis::Entity* target : entity.scene.GetEntitiesWithTag(tag))
            {
                if (target == nullptr || target == m_owner || !target->Active() ||
                    damaged.contains(target) || !target->HasComponent<Canis::Transform>())
                {
                    continue;
                }

                const float distance = glm::distance(
                    target->GetComponent<Canis::Transform>().GetGlobalPosition(),
                    _position);
                if (distance > explosionRadius)
                    continue;

                const float falloff = 1.0f - (distance / std::max(0.001f, explosionRadius));
                m_hitCallback(*target, std::max(1, static_cast<int>(std::ceil(damage * falloff))));
                damaged.insert(target);
            }
        }
    }

    bool Bullet::IsValidTarget(const Canis::Entity& _entity) const
    {
        if (targetTags.empty())
            return true;

        return std::find(targetTags.begin(), targetTags.end(), _entity.GetTag()) != targetTags.end();
    }

    namespace
    {
        YAML::Node EncodeTargetTags(const std::vector<Canis::TagId>& _tags)
        {
            YAML::Node node(YAML::NodeType::Sequence);
            for (const Canis::TagId tag : _tags)
                node.push_back(Canis::GetTagName(tag));
            return node;
        }

        std::vector<Canis::TagId> DecodeTargetTags(const YAML::Node& _node)
        {
            std::vector<Canis::TagId> tags = {};
            if (!_node || !_node.IsSequence())
                return tags;

            for (const YAML::Node& tagNode : _node)
                tags.push_back(Canis::RegisterTag(tagNode.as<std::string>("")));

            return tags;
        }
    }

}

// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Bullet
template<> void Canis::EditorExports<SuperPupUtilities::Bullet>::Register(Canis::ScriptConf& bulletConf)
{
    using namespace SuperPupUtilities;
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, damage);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, speed);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, lifeTime);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, gravity);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, destroyOnImpact);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, destroyEntityWhenDone);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, autoLaunch);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, collisionMask);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, hitImpulse);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, impactPrefab);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, explosionRadius);
    REGISTER_PROPERTY(bulletConf, SuperPupUtilities::Bullet, targetTags);
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Bullet
namespace SuperPupUtilities
{
    Canis::ScriptConf bulletConf = {};

    void RegisterBulletScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Bullet>::Register(bulletConf);
        DEFAULT_CONFIG_AND_REQUIRED(bulletConf, SuperPupUtilities::Bullet, Canis::Transform);

        bulletConf.Encode = [](YAML::Node& _node, Canis::Entity& _entity) -> void
        {
            Bullet* component = _entity.GetScript<Bullet>();
            if (component == nullptr)
                return;

            YAML::Node bulletNode;
            bulletNode["damage"] = component->damage;
            bulletNode["speed"] = component->speed;
            bulletNode["lifeTime"] = component->lifeTime;
            bulletNode["gravity"] = component->gravity;
            bulletNode["destroyOnImpact"] = component->destroyOnImpact;
            bulletNode["destroyEntityWhenDone"] = component->destroyEntityWhenDone;
            bulletNode["autoLaunch"] = component->autoLaunch;
            bulletNode["collisionMask"] = component->collisionMask;
            bulletNode["hitImpulse"] = component->hitImpulse;
            bulletNode["impactPrefab"] = component->impactPrefab;
            bulletNode["explosionRadius"] = component->explosionRadius;
            bulletNode["targetTags"] = EncodeTargetTags(component->targetTags);
            _node[Bullet::ScriptName] = bulletNode;
        };

        bulletConf.Decode = [](YAML::Node& _node, Canis::Entity& _entity, bool _callCreate) -> void
        {
            YAML::Node bulletNode = _node[Bullet::ScriptName];
            if (!bulletNode)
                return;

            Bullet* component = _entity.GetScript<Bullet>();
            if (component == nullptr)
                component = _entity.AddScript<Bullet>(_callCreate);

            if (component == nullptr)
                return;

            component->damage = bulletNode["damage"].as<int>(component->damage);
            component->speed = bulletNode["speed"].as<float>(component->speed);
            component->lifeTime = bulletNode["lifeTime"].as<float>(component->lifeTime);
            component->gravity = bulletNode["gravity"].as<float>(component->gravity);
            component->destroyOnImpact = bulletNode["destroyOnImpact"].as<bool>(component->destroyOnImpact);
            component->destroyEntityWhenDone = bulletNode["destroyEntityWhenDone"].as<bool>(component->destroyEntityWhenDone);
            component->autoLaunch = bulletNode["autoLaunch"].as<bool>(component->autoLaunch);
            component->collisionMask = bulletNode["collisionMask"].as<Canis::Mask>(component->collisionMask);
            component->hitImpulse = bulletNode["hitImpulse"].as<float>(component->hitImpulse);
            component->impactPrefab = bulletNode["impactPrefab"].as<Canis::SceneAssetHandle>(component->impactPrefab);
            component->explosionRadius = bulletNode["explosionRadius"].as<float>(component->explosionRadius);
            component->targetTags = DecodeTargetTags(bulletNode["targetTags"]);
        };

        bulletConf.DrawInspector = [](Canis::Editor& _editor, Canis::Entity& _entity, const Canis::ScriptConf& _conf) -> void
        {
            Bullet* component = _entity.GetScript<Bullet>();
            if (component == nullptr)
                return;

            DrawInspectorField(_editor, "damage", _conf.name.c_str(), component->damage);
            DrawInspectorField(_editor, "speed", _conf.name.c_str(), component->speed);
            DrawInspectorField(_editor, "lifeTime", _conf.name.c_str(), component->lifeTime);
            DrawInspectorField(_editor, "gravity", _conf.name.c_str(), component->gravity);
            DrawInspectorField(_editor, "destroyOnImpact", _conf.name.c_str(), component->destroyOnImpact);
            DrawInspectorField(_editor, "destroyEntityWhenDone", _conf.name.c_str(), component->destroyEntityWhenDone);
            DrawInspectorField(_editor, "autoLaunch", _conf.name.c_str(), component->autoLaunch);
            DrawInspectorField(_editor, "collisionMask", _conf.name.c_str(), component->collisionMask);
            DrawInspectorField(_editor, "hitImpulse", _conf.name.c_str(), component->hitImpulse);
            DrawInspectorField(_editor, "impactPrefab", _conf.name.c_str(), component->impactPrefab);
            DrawInspectorField(_editor, "explosionRadius", _conf.name.c_str(), component->explosionRadius);

            if (ImGui::Button(("Add Target Tag##" + _conf.name).c_str()))
                component->targetTags.emplace_back();

            for (size_t i = 0; i < component->targetTags.size(); ++i)
            {
                std::string tag = Canis::GetTagName(component->targetTags[i]);
                const std::string indexId = _conf.name + std::to_string(i);
                DrawInspectorField(_editor, "targetTag", indexId.c_str(), tag);
                component->targetTags[i] = Canis::RegisterTag(tag);

                if (ImGui::Button(("Remove##tag" + indexId).c_str()))
                {
                    component->targetTags.erase(component->targetTags.begin() + i);
                    --i;
                }
            }

            ImGui::Text("Launched: %s", component->IsLaunched() ? "Yes" : "No");
        };

        _app.RegisterScript(bulletConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(bulletConf, Bullet)

}
