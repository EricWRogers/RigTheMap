#pragma once
#include <RigTheMap/Gameplay.hpp>
#include <cstddef>
#include <cstdint>
namespace RigTheMap
{
enum class CombatEventKind : int
{
    Shot = 0,
    HammerSwing = 1,
    HammerImpact = 2,
    SharkLaunch = 3,
    SharkImpact = 4
};
enum class CombatHit : int
{
    Miss = 0,
    World = 1,
    Player = 2,
    Construction = 3
};
// Host-authored bounded visual history. Never an input or an alternate damage path.
struct CombatEvent
{
    std::uint64_t serial = 0;
    std::uint32_t shooter = 0, target = 0;
    int weapon = 0;
    CombatEventKind kind = CombatEventKind::Shot;
    CombatHit hit = CombatHit::Miss;
    bool startsShot = false;
    Detail::Vec3 origin{0}, direction{0}, point{0}, normal{0};
};
inline constexpr std::size_t maxCombatEvents = 96;
inline constexpr float hammerImpactSeconds = .22f;
inline constexpr float hammerCycleSeconds = .60f;
} // namespace RigTheMap
