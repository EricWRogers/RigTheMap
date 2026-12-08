#pragma once
#include <Canis/Math.hpp>
#include <algorithm>
#include <cmath>
namespace Detail
{
using Vec3 = Canis::Vector3;

using Canis::Cross;
using Canis::Dot;
using Canis::Length;
using Canis::SafeNormalize;

inline float RayCapsule(Vec3 _origin, Vec3 _direction, Vec3 _feet, float _maxDistance, float _inflate = 0)
{
    float radius = .5f + _inflate, nearest = _maxDistance;
    auto sphere = [&](Vec3 _centre) {
        Vec3 v = _origin - _centre;
        float b = Dot(v, _direction), c = Dot(v, v) - radius * radius, disc = b * b - c;
        if (c <= 0)
            nearest = 0;
        else if (disc >= 0)
        {
            float t = -b - Canis::Sqrt(disc);
            if (t >= 0)
                nearest = Canis::Min(nearest, t);
        }
    };
    sphere(_feet + Vec3{0, .5f, 0});
    sphere(_feet + Vec3{0, 1.5f, 0});
    Vec3 v = _origin - _feet;
    float a = _direction.x * _direction.x + _direction.z * _direction.z;
    float b = v.x * _direction.x + v.z * _direction.z, c = v.x * v.x + v.z * v.z - radius * radius;
    if (c <= 0 && v.y >= .5f && v.y <= 1.5f)
        nearest = 0;
    if (a > .000001f && b * b - a * c >= 0)
    {
        float t = (-b - Canis::Sqrt(b * b - a * c)) / a, y = v.y + t * _direction.y;
        if (t >= 0 && y >= .5f && y <= 1.5f)
            nearest = Canis::Min(nearest, t);
    }
    return nearest;
}
struct Magazine
{
    int ammo = 30;
    float cooldown = 0, reload = 0;
    void Tick(float _dt, int _capacity)
    {
        cooldown = Canis::Max(0.f, cooldown - _dt);
        if (cooldown < .000001f)
            cooldown = 0;
        if (reload > 0)
        {
            reload -= _dt;
            if (reload <= 0)
            {
                reload = 0;
                ammo = _capacity;
            }
        }
    }
    bool Fire(float _interval)
    {
        if (ammo <= 0 || cooldown > 0 || reload > 0)
            return false;
        --ammo;
        cooldown = _interval;
        return true;
    }
    bool BeginReload(float _duration, int _capacity)
    {
        if (reload > 0 || ammo == _capacity)
            return false;
        if (_duration > 0)
            reload = _duration;
        else
            ammo = _capacity;
        return true;
    }
};
enum class Surface
{
    Normal,
    Sticky,
    Slippery,
    Bouncy,
    Spikey
};
struct MovementConfig
{
    float walk = 4.7f, sprint = 9.4f, gravity = -18, jumpHeight = 1.2f;
};
struct MoveIntent
{
    float forward = 0, strafe = 0, yaw = 0, pitch = 0;
    bool fire = false, jump = false, sprint = false;
};
inline Vec3 Aim(float _yaw, float _pitch)
{
    return {Canis::Sin(_yaw) * Canis::Cos(_pitch), Canis::Sin(_pitch), -Canis::Cos(_yaw) * Canis::Cos(_pitch)};
}
inline void Move(Vec3 &_p, float &_velocity, MoveIntent &_i, float _dt, const MovementConfig &_c,
                 bool _flatFloor = true, bool _grounded = false)
{
    float forward = Canis::Abs(_i.forward) < .4f ? 0 : _i.forward;
    float strafe = Canis::Abs(_i.strafe) < .4f ? 0 : _i.strafe;
    float magnitude = Canis::Max(1.f, Canis::Length(Canis::Vector2(forward, strafe)));
    float speed = (_i.sprint ? _c.sprint : _c.walk) / magnitude;
    _p.x += (Canis::Sin(_i.yaw) * forward + Canis::Cos(_i.yaw) * strafe) * speed * _dt;
    _p.z += (-Canis::Cos(_i.yaw) * forward + Canis::Sin(_i.yaw) * strafe) * speed * _dt;
    if (_i.jump && (_grounded || (_flatFloor && _p.y <= .001f)))
        _velocity = Canis::Sqrt(-2 * _c.gravity * _c.jumpHeight);
    _i.jump = false;
    _velocity = Canis::Max(-53.f, _velocity + _c.gravity * _dt);
    _p.y += _velocity * _dt;
    if (_flatFloor && _p.y < 0)
    {
        _p.y = 0;
        _velocity = 0;
    }
}
} // namespace Detail
