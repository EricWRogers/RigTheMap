#include "PresentationSupport.hpp"

#include <Canis/Scene.hpp>
#include <Canis/AssetManager.hpp>
#include <Canis/Components.hpp>
#include <RigTheMap/CombatEffects.hpp>
#include <RigTheMap/CombatEvent.hpp>
#include <RigTheMap/EffectEmitter.hpp>
#include <RigTheMap/CombatFeedback.hpp>
#include <SuperPupUtilities/Bullet.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>

namespace RigTheMap
{
using namespace Canis;

namespace
{
using V = Vector3;
void Trace(const char *_event, std::uint64_t _serial, V _p)
{
    if (std::getenv("RTM_COMBAT_TRACE"))
        std::ofstream("combat-effects-validation.jsonl", std::ios::app)
            << "{\"event\":\"" << _event << "\",\"serial\":" << _serial << ",\"point\":[" << _p.x << ','
            << _p.y << ',' << _p.z << "]}\n";
}
} // namespace
struct CombatEffects::Impl
{
    struct Shot
    {
        Entity head = nullptr, line = nullptr;
        std::unique_ptr<SuperPupUtilities::Bullet> bullet;
        CombatEvent event;
        V birth{0}, start{0}, end{0}, tail{0}, direction{0, 0, -1};
        float remaining = 0;
        bool impacted = false;
        bool showPlayerImpact = true;
    };
    struct Decal
    {
        Entity entity = nullptr;
        float age = 0;
    };
    Scene &scene;
    std::array<Shot, bulletCapacity> shots;
    std::array<Decal, decalCapacity> decals;
    std::size_t nextShot = 0, nextDecal = 0;
    std::uint64_t totalShots = 0, totalImpacts = 0;
    const CombatFeedback &feedback;
    Impl(Scene &_scene, const CombatFeedback &_feedback) : scene(_scene), feedback(_feedback)
    {
    }

    void Reset()
    {
        for (auto &s : shots)
        {
            if (s.bullet)
            {
                s.bullet->Destroy();
                s.bullet.reset();
            }
            if (s.head)
                s.head.Destroy();
            if (s.line)
                s.line.Destroy();
            s = Shot{};
        }
        for (auto &d : decals)
        {
            if (d.entity)
                d.entity.Destroy();
            d = Decal{};
        }
        totalShots = totalImpacts = 0;
        nextShot = nextDecal = 0;
    }
    void Impact(Shot &_s, V _point, V _normal)
    {
        if (_s.impacted)
            return;
        _s.impacted = true;
        _s.head.GetComponent<Transform>().position = _point;
        _s.end = _point;
        if (_s.event.hit == CombatHit::Player)
        {
            if (_s.showPlayerImpact)
                EffectEmitter::Spawn(scene, feedback.playerImpact, _point, Quaternion(1, 0, 0, 0));
            return;
        }
        if (_s.event.hit != CombatHit::World && _s.event.hit != CombatHit::Construction)
            return;
        if (!IsFinite(_normal) || Length(_normal) < .001f)
            return;
        _normal = Normalize(_normal);
        auto &d = decals[nextDecal++ % decalCapacity];
        if (!d.entity)
            d.entity = SpawnPrefab(scene, feedback.decal, false);
        if (!d.entity)
            return;
        EffectEmitter::Spawn(scene, feedback.surfaceImpact, _point, RotationBetweenVectors(V(0, 0, -1), _normal));
        d.age = 0;
        d.entity.SetActive(true);
        auto &t = d.entity.GetComponent<Transform>();
        t.position = _point + _normal * .003f;
        t.rotation = RotationBetweenVectors(V(0, 0, 1), _normal);
        t.scale = V(.18f, .18f, 1);
        d.entity.GetComponent<Material>().color = {1, 1, 1, .65882355f};
        ++totalImpacts;
        Trace("decal", _s.event.serial, _point);
    }
    void Launch(const CombatEvent &_event, V _muzzle, bool _showPlayerImpact)
    {
        if (_event.kind == CombatEventKind::HammerImpact || _event.kind == CombatEventKind::SharkImpact)
        {
            if (_event.hit == CombatHit::Miss)
                return;
            const auto rotation = RotationBetweenVectors(V(0, 0, -1), _event.normal);
            if (_event.hit != CombatHit::Player)
                EffectEmitter::Spawn(scene, feedback.surfaceImpact, _event.point, rotation);
            else if (_showPlayerImpact)
                EffectEmitter::Spawn(scene, feedback.playerImpact, _event.point, rotation);
            return;
        }
        if (_event.kind != CombatEventKind::Shot)
            return;
        V origin = _event.origin, direction = _event.direction;
        if (!IsFinite(origin) || !IsFinite(direction) || Length(direction) < .001f)
            return;
        auto &s = shots[nextShot++ % bulletCapacity];
        if (!s.head)
        {
            // Stable canonical Entity storage is required by ScriptableEntity.
            s.head = SpawnPrefab(scene, feedback.tracer, false);
            s.line = SpawnPrefab(scene, feedback.tracer, false);
            if (!s.head || !s.line)
                return;
            s.bullet = std::make_unique<SuperPupUtilities::Bullet>(*s.head.TryGet());
            s.bullet->Create();
            s.bullet->damage = 0;
            s.bullet->speed = 80;
            s.bullet->lifeTime = 2;
            s.bullet->gravity = 0;
            s.bullet->destroyOnImpact = true;
            s.bullet->destroyEntityWhenDone = false;
            s.bullet->autoLaunch = false;
            s.bullet->hitImpulse = 0;
            s.bullet->explosionRadius = 0;
            s.bullet->impactPrefab = {};
            s.bullet->Ready();
            s.bullet->SetHitCallback([this, &s](Entity &_hit, int) {
                V segment = s.end - s.start;
                float distance = Length(segment);
                if (distance < .00001f)
                    return;
                for (const auto &actual :
                     scene.RaycastAll(s.start, segment / distance, distance, s.bullet->collisionMask))
                    if (actual.entity == _hit && actual.entity.IsActive())
                    {
                        Impact(s, actual.point, actual.normal);
                        return;
                    }
            });
        }
        s.event = _event;
        s.impacted = false;
        s.showPlayerImpact = _showPlayerImpact;
        direction = Normalize(direction);
        V confirmed = _event.point;
        if (!IsFinite(confirmed))
            confirmed = origin;
        if (_event.hit == CombatHit::Miss && Distance(confirmed, origin) < .001f)
            confirmed = origin + direction * 160.f;
        // Converge from the visible barrel onto the host's confirmed hit.
        const V offset = _muzzle - origin;
        const float offsetLength = Length(offset);
        RaycastHit obstruction;
        V muzzle = _muzzle;
        if (!IsFinite(muzzle) || offsetLength > 2.f ||
            (offsetLength > .0001f && scene.Raycast(origin, offset / offsetLength, obstruction, offsetLength)))
            muzzle = origin;
        origin = muzzle;
        s.direction =
            Length(confirmed - origin) > .00001f ? Normalize(confirmed - origin) : direction;
        s.birth = s.start = s.end = s.tail = origin;
        s.remaining = Distance(confirmed, origin);
        s.bullet->Launch(origin, RotationBetweenVectors(V(0, 0, -1), s.direction));
        s.head.GetComponent<Transform>().scale = V(.035f, .035f, .09f);
        s.head.GetComponent<Material>().color = {1, .9f, .5f, 1};
        s.line.SetActive(false);
        ++totalShots;
        Trace("launch", _event.serial, origin);
    }
    void Update(float _dt)
    {
        if (!IsFinite(_dt) || _dt < 0)
            _dt = 0;
        for (auto &d : decals)
            if (d.entity && d.entity.Active())
            {
                d.age += _dt;
                if (d.age >= 8)
                    d.entity.SetActive(false);
                else
                    d.entity.GetComponent<Material>().color.a =
                        .65882355f * Clamp((8 - d.age) / 2, 0.f, 1.f);
            }
        for (auto &s : shots)
        {
            if (!s.bullet || !s.head)
                continue;
            if (!s.bullet->IsLaunched())
            {
                s.line.SetActive(false);
                continue;
            }
            if (_dt <= 0)
                continue;
            s.start = s.head.GetComponent<Transform>().position;
            const float travel = Min(80 * _dt, s.remaining);
            s.end = s.start + s.direction * travel;
            // Keep Bullet's lifetime dt intact while capping its real movement
            // to a confirmed hit. Never tick it a second time through Scene.
            s.bullet->speed = travel / _dt;
            s.bullet->Update(_dt);
            s.remaining = Max(0.f, s.remaining - travel);
            if (s.remaining <= .0001f && !s.impacted)
            {
                if (s.event.hit != CombatHit::Miss)
                    Impact(s, s.end, s.event.normal);
                s.bullet->DestroyBullet();
            }
            V head = s.head.GetComponent<Transform>().position;
            float fromOrigin = Max(0.f, Dot(head - s.birth, s.direction));
            s.tail = head - s.direction * Min(1.f, fromOrigin);
            const float length = Distance(head, s.tail);
            auto &t = s.line.GetComponent<Transform>();
            t.position = (head + s.tail) * .5f;
            t.rotation = RotationBetweenVectors(V(0, 0, -1), s.direction);
            t.scale = {.016f, .016f, length};
            s.line.GetComponent<Material>().color = {1, .75f, .25f, .8f};
            s.line.SetActive(s.bullet->IsLaunched() && length > .0001f);
            Trace("head", s.event.serial, head);
        }
    }
};
CombatEffects::CombatEffects(Scene &_scene, const CombatFeedback &_feedback)
    : m_impl(std::make_unique<Impl>(_scene, _feedback))
{
}
CombatEffects::~CombatEffects() = default;
void CombatEffects::Reset()
{
    m_impl->Reset();
}
void CombatEffects::Play(const CombatEvent &_event, Vector3 _muzzle, bool _showPlayerImpact)
{
    m_impl->Launch(_event, _muzzle, _showPlayerImpact);
}
void CombatEffects::Update(float _deltaTime)
{
    m_impl->Update(_deltaTime);
}
CombatEffects::Stats CombatEffects::GetStats() const
{
    Stats result;
    result.shots = m_impl->totalShots;
    result.impacts = m_impl->totalImpacts;
    for (const auto &s : m_impl->shots)
    {
        result.ownedEntities += bool(s.head) + bool(s.line);
        result.activeBullets += s.head && s.bullet && s.bullet->IsLaunched();
    }
    for (const auto &d : m_impl->decals)
    {
        result.ownedEntities += bool(d.entity);
        result.activeDecals += d.entity && d.entity.Active();
    }
    return result;
}
std::vector<CombatEffects::Sample> CombatEffects::Samples() const
{
    std::vector<Sample> result;
    for (const auto &s : m_impl->shots)
        if (s.head && s.bullet && s.event.serial)
            result.push_back({s.event.serial, s.head.GetComponent<Transform>().position, s.tail,
                              s.bullet->IsLaunched(), s.bullet->damage});
    return result;
}
} // namespace RigTheMap
