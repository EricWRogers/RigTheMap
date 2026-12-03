#pragma once
#include <RigTheMap/CombatEvent.hpp>
#include <algorithm>
#include <cmath>

namespace RigTheMap
{
struct HammerMotionVec3
{
    float x = 0, y = 0, z = 0;
};
struct HammerMotionQuaternion
{
    float w = 1, x = 0, y = 0, z = 0;
};
enum class HammerSwingPhase
{
    Rest,
    Windup,
    Slam,
    FollowThrough,
    Recovery
};
struct HammerSwingPose
{
    HammerMotionVec3 localPosition;
    HammerMotionQuaternion localRotation;
    float progress = 0;
    HammerSwingPhase phase = HammerSwingPhase::Rest;
    float impactFactor = 0;
};
// Camera-local additive grip offsets: +X right, +Y up, -Z forward.
// Unwrapped pitch only: no Euler wrapping, shortest-path surprises, or look-at singularities.
inline constexpr float hammerWindupSeconds = .12f;
inline constexpr float hammerFollowThroughSeconds = .30f;
namespace HammerMotionDetail
{
struct Key
{
    float time;
    HammerMotionVec3 position;
    float pitch;
};
inline constexpr Key keys[] = {{0, {}, 0},
                               {hammerWindupSeconds, {.08f, .48f, .12f}, 1.40f},
                               {hammerImpactSeconds, {-.06f, -.26f, -.20f}, -1.15f},
                               {hammerFollowThroughSeconds, {-.08f, -.42f, -.25f}, -1.45f},
                               {hammerCycleSeconds, {}, 0}};
inline float Ease(float _t) noexcept
{
    return Canis::Clamp(_t * _t * _t * (_t * (_t * 6 - 15) + 10), 0.f, 1.f);
}
inline float Mix(float _a, float _b, float _t) noexcept
{
    return _a + (_b - _a) * _t;
}
} // namespace HammerMotionDetail
inline HammerSwingPose SampleHammerSwing(float _ageSeconds) noexcept
{
    HammerSwingPose pose;
    if (!Canis::IsFinite(_ageSeconds) || _ageSeconds <= 0)
        return pose;
    pose.progress = Canis::Min(_ageSeconds / hammerCycleSeconds, 1.f);
    if (_ageSeconds >= hammerCycleSeconds)
        return pose;
    pose.phase = _ageSeconds < hammerWindupSeconds          ? HammerSwingPhase::Windup
                 : _ageSeconds < hammerImpactSeconds        ? HammerSwingPhase::Slam
                 : _ageSeconds < hammerFollowThroughSeconds ? HammerSwingPhase::FollowThrough
                                                            : HammerSwingPhase::Recovery;
    using namespace HammerMotionDetail;
    for (unsigned i = 1; i < sizeof(keys) / sizeof(keys[0]); ++i)
    {
        const auto &a = keys[i - 1];
        const auto &b = keys[i];
        if (_ageSeconds > b.time)
            continue;
        const float t = Ease((_ageSeconds - a.time) / (b.time - a.time));
        pose.localPosition = {Mix(a.position.x, b.position.x, t), Mix(a.position.y, b.position.y, t),
                              Mix(a.position.z, b.position.z, t)};
        const float halfPitch = Mix(a.pitch, b.pitch, t) * .5f;
        pose.localRotation = {Canis::Cos(halfPitch), Canis::Sin(halfPitch), 0, 0};
        break;
    }
    // A bounded visual accent, NOT an event or damage permission.
    constexpr float rise = .04f, fall = .08f;
    const float distance = _ageSeconds - hammerImpactSeconds;
    const float width = distance < 0 ? rise : fall;
    pose.impactFactor = Ease(Canis::Clamp(1.f - Canis::Abs(distance) / width, 0.f, 1.f));
    return pose;
}
// Presentation-only clock. Call Start only for a fresh accepted HammerSwing event.
// Update returns one visual impact-boundary pulse; it must never apply gameplay damage.
class HammerSwingController
{
  public:
    bool Start() noexcept
    {
        if (m_active)
            return false;
        m_age = 0;
        m_impactPassed = false;
        m_active = true;
        return true;
    }
    bool Update(float _dt) noexcept
    {
        if (!m_active || !Canis::IsFinite(_dt) || _dt <= 0)
            return false;
        m_age += Canis::Min(_dt, hammerCycleSeconds - m_age);
        const bool impact = !m_impactPassed && m_age >= hammerImpactSeconds;
        m_impactPassed = m_impactPassed || impact;
        if (m_age >= hammerCycleSeconds)
            m_active = false;
        return impact;
    }
    void Reset() noexcept
    {
        m_age = 0;
        m_active = false;
        m_impactPassed = false;
    }
    bool Active() const noexcept
    {
        return m_active;
    }
    float AgeSeconds() const noexcept
    {
        return m_age;
    }
    HammerSwingPose Pose() const noexcept
    {
        return SampleHammerSwing(m_age);
    }

  private:
    float m_age = 0;
    bool m_active = false, m_impactPassed = false;
};
} // namespace RigTheMap
