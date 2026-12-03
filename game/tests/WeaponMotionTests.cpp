#include <RigTheMap/Weapons/WeaponMotion.hpp>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace RigTheMap;
int main()
{
    const auto rest = SampleHammerSwing(0);
    assert(rest.phase == HammerSwingPhase::Rest);
    assert(rest.localPosition.x == 0 && rest.localPosition.y == 0 && rest.localPosition.z == 0);
    assert(rest.localRotation.w == 1 && rest.localRotation.x == 0);
    assert(rest.progress == 0 && rest.impactFactor == 0);
    const auto windup = SampleHammerSwing(.06f);
    const auto apex = SampleHammerSwing(.12f);
    const auto impact = SampleHammerSwing(hammerImpactSeconds);
    const auto follow = SampleHammerSwing(.30f);
    const auto recovery = SampleHammerSwing(.45f);
    assert(windup.phase == HammerSwingPhase::Windup);
    assert(apex.phase == HammerSwingPhase::Slam);
    assert(impact.phase == HammerSwingPhase::FollowThrough && impact.impactFactor == 1);
    assert(follow.phase == HammerSwingPhase::Recovery);
    assert(recovery.phase == HammerSwingPhase::Recovery);
    assert(apex.localPosition.y > .40f && windup.localPosition.y > .15f);
    assert(apex.localPosition.y - impact.localPosition.y > .65f);
    assert(follow.localPosition.y < impact.localPosition.y);
    const float angularDot =
        apex.localRotation.w * impact.localRotation.w + apex.localRotation.x * impact.localRotation.x;
    assert(2 * std::acos(std::abs(angularDot)) > 2.0f); // >114 degrees
    for (int i = 0; i <= 6000; ++i)
    {
        const float age = i * .0001f;
        const auto pose = SampleHammerSwing(age);
        const auto prev = SampleHammerSwing(age - .0001f);
        const auto q = pose.localRotation;
        assert(std::isfinite(q.w) && std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z));
        assert(std::abs(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z - 1) < .00001f);
        assert(q.w * prev.localRotation.w + q.x * prev.localRotation.x > .999f);
        assert(std::abs(pose.localPosition.y - prev.localPosition.y) < .005f);
        assert(std::abs(pose.localPosition.x) < .5f && std::abs(pose.localPosition.y) < 1);
        assert(std::abs(pose.localPosition.z) < .5f);
        assert(pose.progress >= 0 && pose.progress <= 1);
        assert(pose.impactFactor >= 0 && pose.impactFactor <= 1);
    }
    for (float age : {-1.f, 0.f, hammerCycleSeconds, 100.f, std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
    {
        const auto pose = SampleHammerSwing(age);
        assert(pose.phase == HammerSwingPhase::Rest);
        assert(pose.localPosition.y == 0 && pose.localRotation.w == 1);
    }
    assert(SampleHammerSwing(.599f).localPosition.y > -.001f);
    HammerSwingController controller;
    assert(!controller.Active() && !controller.Update(1));
    assert(controller.Start() && !controller.Start());
    for (float dt :
         {0.f, -1.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
    {
        assert(!controller.Update(dt));
        assert(controller.AgeSeconds() == 0 && controller.Active());
    }
    assert(!controller.Update(.12f));
    assert(controller.Pose().localPosition.y > .4f);
    assert(controller.Update(.101f));
    assert(!controller.Update(.001f));
    assert(!controller.Update(10));
    assert(!controller.Active() && controller.Pose().phase == HammerSwingPhase::Rest);
    assert(controller.Start());
    assert(controller.Update(std::numeric_limits<float>::max())); // skipped frames still one crossing
    assert(!controller.Update(1));
    assert(controller.Start());
    controller.Update(.1f);
    controller.Reset(); // switch/death/menu cancel before impact
    assert(!controller.Active() && !controller.Update(1));
    assert(controller.AgeSeconds() == 0 && controller.Pose().progress == 0);
    assert(controller.Start() && controller.Update(hammerImpactSeconds));
    assert(!controller.Update(0) && !controller.Update(.01f));
    controller.Reset();
    std::cout << "WeaponMotionTests passed\n";
}
