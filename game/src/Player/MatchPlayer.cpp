#include <Construction/ConstructionRules.hpp>
#include <Player/MatchHealth.hpp>
#include <Simulation.hpp>

using namespace Canis;

void Simulation::UpdatePlayer(Player &_player, float _dt)
{
    if (_player.health <= 0)
    {
        if (_player.lives > 0)
        {
            _player.respawn -= _dt;
            if (_player.respawn <= 0)
                Spawn(_player);
        }
        return;
    }
    if (_player.position.y < -10)
    {
        MatchHealth::Fall(_player, phase, config);
        return;
    }
    auto old = _player.position;
    const auto surface = SurfaceAt(_player);
    if (surface == Player::Surface::Spikey && phase == Phase::Fight)
    {
        MatchHealth::SpikeDamage(_player, 60.f * _dt, config);
        if (_player.health == 0)
            return;
    }
    _player.blind = Max(0.f, _player.blind - _dt);
    MovePlayer(_player, surface, _dt);
    for (auto &block : blocks)
    {
        ConstructionRules::TryHealthPickup(_player, block);
        ResolveBlock(_player, block, old);
    }
    _player.placementRotation = Remainder(_player.placementRotation + _player.rotateDirection * 70 * _dt, 360.f);
    UpdateWeapon(_player, _dt);
}
