#pragma once
#include <Gameplay.hpp>
#include <cstdint>
#include <string>
using Detail::Vec3;
struct Player
{
    uint32_t id = 0;
    std::string name;
    float health = 100;
    int team = 0, lives = 3, kills = 0, deaths = 0, builds = 3, points = 10, selected = 0, primary = 0;
    int building = 0, rotateDirection = 0;
    float placementRotation = 0;
    int spawnLane = 0;
    bool ready = false, grounded = true;
    using Surface = Detail::Surface;
    Surface surface = Surface::Normal;
    Vec3 position{0}, knockback{0}, slippery{0};
    float blind = 0;
    float hammerWindup = 0;
    float velocity = 0, respawn = 0;
    Detail::MoveIntent input;
    Detail::Magazine weapon;
    int ammoBank[6] = {30, 30, 0, 3, 6, 1000};
};
