#pragma once
#include <RigTheMap/Player/Player.hpp>
#include <array>
namespace RigTheMap
{
struct Building
{
    const char *name;
    const char *model;
    Vec3 halfSize;
    Vec3 center;
    bool rotatesToSurface = false;
    bool solid = true;
};

// The reference wall is a one-sided mesh. It has no movement or bullet collider.
inline const std::array<Building, 7> buildings{{
    {"Ice", "Ice", {4.2668f, .009680134f, 4.37825f}, {0, 0, 0}},
    {"Tower", "Tower", {2, 4.5505f, 2.7151f}, {0, 2.0255f, 0}, true},
    {"Trench Barricade", "TrenchBarricade", {2.5f, 1, 1.25f}, {0, 1, 0}, true},
    {"Jump Pad", "JumpPad", {1.302843f, .237f, 1.302843f}, {0, .237f, 0}},
    {"Spike Trap", "SpikeTrap", {1.4644f, .049f, 1.0688f}, {-.306f, .039f, -.085f}},
    {"Health Pack Spawn", "HealthPackSpawner", {.5f, .015f, .5f}, {0, 0, 0}, true},
    {"One Way Wall", "OWW", {4.725f, 1.5226f, .015f}, {0, 1.2311f, 0}, false, false},
}};
struct Block
{
    uint32_t owner = 0;
    int kind = 2;
    float x = 0, z = 0;
    float y = 0, rotation = 0;
    Vec3 normal{0, 1, 0};
    bool pickupAvailable = true;
};
inline Canis::Quaternion BlockRotation(const Block &_block, const Building &_building)
{
    Vec3 up(0, 1, 0);
    if (_building.rotatesToSurface)
        up = Canis::SafeNormalize(_block.normal, up);
    const Canis::Quaternion align = Canis::RotationBetweenVectors(Vec3(0, 1, 0), up);
    return align * Canis::AngleAxis(_block.rotation * Canis::DEG2RAD, Vec3(0, 1, 0));
}

inline Vec3 LocalPoint(const Block &_block, const Building &_building, Vec3 _point)
{
    return Canis::Conjugate(BlockRotation(_block, _building)) * (_point - Vec3(_block.x, _block.y, _block.z));
}

inline float BlockRay(const Block &_b, const Building &_building, Vec3 _origin, Vec3 _direction,
                      float _maxDistance, float _inflate = 0)
{
    if (!_building.solid)
        return _maxDistance;
    const Vec3 localOrigin = LocalPoint(_b, _building, _origin);
    const Vec3 o = localOrigin - _building.center;
    const Vec3 d = LocalPoint(_b, _building, _origin + _direction) - localOrigin;
    const Vec3 h = _building.halfSize;
    float a[3] = {o.x, o.y, o.z}, v[3] = {d.x, d.y, d.z},
          e[3] = {h.x + _inflate, h.y + _inflate, h.z + _inflate};
    float low = 0, high = _maxDistance;
    for (int i = 0; i < 3; ++i)
    {
        if (Canis::Abs(v[i]) < .000001f)
        {
            if (Canis::Abs(a[i]) > e[i])
                return _maxDistance;
        }
        else
        {
            float l = (-e[i] - a[i]) / v[i], r = (e[i] - a[i]) / v[i];
            if (l > r)
                std::swap(l, r);
            low = Canis::Max(low, l);
            high = Canis::Min(high, r);
        }
    }
    return high >= low ? low : _maxDistance;
}
inline bool Overlaps(const Block &_b, const Building &_building, Vec3 _p, float _radius = .5f)
{
    if (!_building.solid)
        return false;
    const Vec3 local = LocalPoint(_b, _building, _p) - _building.center;
    const Vec3 h = _building.halfSize;
    return Canis::Abs(local.x) < h.x + _radius && Canis::Abs(local.z) < h.z + _radius && local.y < h.y &&
           local.y + 2 > -h.y;
}
} // namespace RigTheMap
