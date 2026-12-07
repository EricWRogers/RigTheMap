#include <Simulation.hpp>

using namespace Canis;
using namespace Detail;

Player::Surface Simulation::SurfaceAt(const Player &_player) const
{
    Surface surface = _player.surface;
    for (const auto &b : blocks)
    {
        const auto &building = buildingRules[b.kind];
        Vec3 q = LocalPoint(b, building, _player.position) - building.center, h = building.halfSize;
        if (Abs(q.x) < h.x + .5f && Abs(q.z) < h.z + .5f && Abs(q.y - h.y) < .5f)
        {
            if (b.kind == 0)
                surface = Surface::Slippery;
            if (b.kind == 3)
                surface = Surface::Bouncy;
            if (b.kind == 4)
                surface = Surface::Spikey;
        }
    }
    return surface;
}

void Simulation::MovePlayer(Player &_player, Player::Surface _surface, float _dt) const
{
    const auto old = _player.position;
    if (_surface == Surface::Bouncy && _player.grounded && _player.velocity <= 0)
    {
        _player.velocity = Sqrt(25 * -.6f * movement.gravity);
        _player.grounded = false;
    }
    Move(_player.position, _player.velocity, _player.input, _dt, movement, !worldMove, _player.grounded);
    Vec3 delta = _player.position - old;
    if (_surface == Surface::Sticky)
    {
        delta.x *= .15f;
        delta.z *= .15f;
    }
    if (_surface == Surface::Slippery)
    {
        // Keep ice momentum in units of displacement per original 60 Hz step.
        const float stepScale = _dt * 60.f;
        const Vec3 planar = Vec3{delta.x, 0, delta.z} / stepScale;
        if (Dot(_player.slippery, _player.slippery) < .0001f)
            _player.slippery = planar * 2.2f;
        constexpr float retention = .989f;
        const float decay = Pow(retention, stepScale);
        const float traction = .05f * (1.f - decay) / (1.f - retention);
        _player.slippery = _player.slippery * decay + planar * traction;
        delta.x = _player.slippery.x * stepScale;
        delta.z = _player.slippery.z * stepScale;
    }
    else if (_surface != Surface::Sticky)
        _player.slippery = {};
    _player.position = old + delta + _player.knockback * _dt;
    _player.knockback = _player.knockback * Exp(-8 * _dt);
    if (Dot(_player.knockback, _player.knockback) < .01f)
        _player.knockback = {};
    Vec3 proposed = _player.position;
    if (worldMove)
    {
        Vec3 resolved = worldMove(old, proposed);
        if (IsFinite(resolved.x) && IsFinite(resolved.y) && IsFinite(resolved.z))
            _player.position = resolved;
        else
            _player.position = old;
        _player.grounded = _player.velocity <= 0 && _player.position.y > proposed.y + .00001f;
        // Collision correction is not a launch impulse (notably on upward steps).
        // Preserve intentional jump velocity when the resolver leaves Y unchanged.
        if (Abs(_player.position.y - proposed.y) > .00001f)
            _player.velocity = 0;
    }
    else
        _player.grounded = _player.position.y <= .001f;
}

void Simulation::ResolveBlock(Player &_player, const Block &_block, Vec3 _old) const
{
    if (Overlaps(_block, buildingRules[_block.kind], _player.position))
    {
        const auto &building = buildingRules[_block.kind];
        const float top = _block.y + building.halfSize.y + building.center.y;
        if (_player.velocity <= 0 && _old.y >= top - .25f)
        {
            _player.position.y = top;
            _player.velocity = 0;
            _player.grounded = true;
        }
        else
        {
            _player.position.x = _old.x;
            _player.position.z = _old.z;
        }
    }
}

void Simulation::PredictMovement(Player &_player, float _dt) const
{
    const auto old = _player.position;
    MovePlayer(_player, SurfaceAt(_player), _dt);
    for (const auto &block : blocks)
        ResolveBlock(_player, block, old);
}
