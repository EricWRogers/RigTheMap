#pragma once

#include <RigTheMap/Gameplay.hpp>
#include <array>
#include <string>
#include <string_view>

namespace RigTheMap
{
struct Map
{
    std::string_view name;
    std::array<std::array<Detail::Vec3, 2>, 2> teamSpawns;
};

// Spawn points use Canis coordinates, with the Unity Z axis reflected.
inline const std::array<Map, 5> maps{{
    {"GameScene",
     {{{{{-2.015f, .477f, 62.021f}, {-10.043f, .39f, 62.064f}}},
       {{{-2.09f, .52f, -45.077f}, {-9.948f, .435f, -44.87f}}}}}},
    // JoshScene has no authored spawn subscene. Its teams start at separated map anchors.
    {"JoshScene", {{{{{18, .192f, 36}, {16, .192f, 36}}}, {{{18, .192f, 20}, {16, .192f, 20}}}}}},
    {"Farm", {{{{{-51, 8, -16.6f}, {-51, 8, -2}}}, {{{28.8f, 8, 10.6f}, {28.8f, 8, 22.5f}}}}}},
    {"IFestMap1",
     {{{{{-30.3f, .04351f, 61.2f}, {-25.5f, .04351f, 61.2f}}},
       {{{14.636f, .20451f, -30.854f}, {19.9f, .20451f, -30.854f}}}}}},
    {"PlazaMap",
     {{{{{20.98f, .395f, 37.649f}, {23.447f, 8.387f, -3.107f}}},
       {{{-16.94f, .39f, 37.43f}, {-19.615f, 8.369f, 30.11f}}}}}},
}};
inline constexpr int mapCount = static_cast<int>(std::tuple_size_v<decltype(maps)>);
} // namespace RigTheMap
