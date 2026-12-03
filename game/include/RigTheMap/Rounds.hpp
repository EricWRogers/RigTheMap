#pragma once
#include <RigTheMap/Weapons/Weapons.hpp>

namespace RigTheMap
{
enum class Phase
{
    Lobby,
    Build,
    Fight,
    Over
};
struct RulesConfig
{
    // Public lobby configuration range; snapshot budgets use the same maxima.
    static constexpr int maxLives = 10, maxBuilds = 10;
    static constexpr unsigned allPrimaryWeapons = (1u << primaryWeaponCount) - 1;
    int lives = 3, builds = 3;
    float buildSeconds = 40, respawnSeconds = 5;
    unsigned primaryWeapons = allPrimaryWeapons;

    bool PrimaryEnabled(int _weapon) const
    {
        return _weapon >= 0 && _weapon < primaryWeaponCount && (primaryWeapons & (1u << _weapon)) != 0;
    }
};
inline const char *PhaseName(Phase _p)
{
    switch (_p)
    {
    case Phase::Lobby:
        return "LOBBY";
    case Phase::Build:
        return "BUILD";
    case Phase::Fight:
        return "FIGHT";
    default:
        return "MATCH OVER";
    }
}
} // namespace RigTheMap
