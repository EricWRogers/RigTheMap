#pragma once
#include <RigTheMap/Gameplay.hpp>
#include <array>
#include <cstdint>
namespace RigTheMap
{
struct Projectile
{
    uint32_t owner = 0, target = 0;
    RigTheMap::Detail::Vec3 position{0}, direction{0};
    float lifetime = 5;
};
struct WeaponData
{
    const char *name;
    float damage, interval, range;
    int magazine;
    float reload;
};
inline constexpr int primaryWeaponCount = 4;
inline constexpr int pistolWeapon = 4;
inline constexpr int buildWeapon = 5;
// WeaponRegistry.asset order, serialized Assets/Data/Weapons values. Hammer uses HammerCooldown.
inline constexpr std::array<WeaponData, 6> weapons{{{"Rifle", 15, .25f, 100, 30, 2},
                                                    {"Shark", 25, 2, 50, 30, 3},
                                                    {"Hammer", 35, .6f, 2, 0, 0},
                                                    {"Shotgun", 5, .5f, 40, 3, 3},
                                                    {"SixShooter", 20, .5f, 100, 6, 1.25f},
                                                    {"StrateGun", 0, 1, 1000, 1000, .01f}}};
} // namespace RigTheMap
