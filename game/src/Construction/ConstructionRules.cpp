#include <Simulation.hpp>
#include <Construction/ConstructionRules.hpp>
#include <Construction/ConstructionRequests.hpp>

using namespace Canis;
using namespace Detail;

void ConstructionRules::BindRequests(NetworkRequestRouter<Simulation> &_router)
{
    _router.Bind(ConstructionRequests::select, [](Simulation &_match, NetworkClientId _sender, int _kind) {
        return Select(_match, _match.players.at(_sender), _kind);
    });
    _router.Bind(ConstructionRequests::scroll, [](Simulation &_match, NetworkClientId _sender, int _direction) {
        return Scroll(_match, _match.players.at(_sender), _direction);
    });
    _router.Bind(ConstructionRequests::rotate, [](Simulation &_match, NetworkClientId _sender, int _direction) {
        return Rotate(_match, _match.players.at(_sender), _direction);
    });
    _router.Bind(ConstructionRequests::place,
        [](Simulation &_match, NetworkClientId _sender, EmptyNetworkRequest) {
            return Place(_match, _match.players.at(_sender));
        });
}

bool ConstructionRules::Select(const Simulation &_match, Player &_player, int _kind)
{
    if (_match.phase != Phase::Build || _kind < 0 || _kind >= int(buildings.size()))
        return false;
    _player.building = _kind;
    return true;
}

bool ConstructionRules::Scroll(const Simulation &_match, Player &_player, int _direction)
{
    if (_match.phase != Phase::Build || _direction < -1 || _direction > 1)
        return false;
    const int count = int(buildings.size());
    _player.building = (_player.building + _direction + count) % count;
    return true;
}

bool ConstructionRules::Rotate(const Simulation &_match, Player &_player, int _direction)
{
    if (_match.phase != Phase::Build || _direction < -1 || _direction > 1)
        return false;
    _player.rotateDirection = _direction;
    return true;
}

bool ConstructionRules::Place(Simulation &_match, Player &_player, std::optional<ConstructionAim> _aim)
{
    if (_match.phase != Phase::Build || _player.health <= 0 || _player.selected != buildWeapon ||
        _player.builds <= 0 || _match.blocks.size() >= 512 || _player.weapon.cooldown > 0 ||
        _player.weapon.reload > 0 || _player.weapon.ammo <= 0)
        return false;

    auto placement = Preview(_match, _player);
    if (_aim)
    {
        if (_aim->kind < 0 || _aim->kind >= int(buildings.size()))
            return false;
        const Vec3 origin = _player.position + Vec3(0, 1.5f, 0);
        const Vec3 delta = _aim->point - origin;
        const float distance = Length(delta);
        if (!IsFinite(distance) || distance < .001f || distance > _match.weaponRules[buildWeapon].range)
            return false;
        placement = Resolve(_match, _player, _aim->kind, origin, delta / distance, distance);
    }

    if (!placement)
        return false;
    _match.blocks.push_back(*placement);
    --_player.builds;
    --_player.weapon.ammo;
    _player.weapon.cooldown = _match.weaponRules[buildWeapon].interval;
    return true;
}

std::optional<Block> ConstructionRules::Preview(const Simulation &_match, const Player &_player)
{
    if (_match.phase != Phase::Build || _player.health <= 0 || _player.selected != buildWeapon || _player.builds <= 0 ||
        _match.blocks.size() >= 512 || _player.weapon.ammo <= 0)
        return std::nullopt;
    return Resolve(_match, _player, _player.building, _player.position + Vec3(0, 1.5f, 0),
                            Aim(_player.input.yaw, _player.input.pitch), std::nullopt);
}

std::optional<Block> ConstructionRules::Resolve(const Simulation &_match, const Player &_player,
                                                int _kind, Vec3 _origin, Vec3 _direction,
                                                std::optional<float> _requestedDistance)
{
    const float range = _match.weaponRules[buildWeapon].range;
    float nearest = _match.worldRay ? _match.worldRay(_origin, _direction, range) : range;
    if (!_match.worldRay && _direction.y < -.00001f)
        nearest = Min(range, -_origin.y / _direction.y);
    if (!IsFinite(nearest) || nearest < 0 || nearest >= range ||
        (_requestedDistance && Abs(nearest - *_requestedDistance) > .25f))
        return std::nullopt;

    Vec3 normal(0, 1, 0);
    if (_match.buildingRules[_kind].rotatesToSurface && _match.worldNormal)
        normal = SafeNormalize(_match.worldNormal(_origin, _direction, nearest + .02f), normal);
    for (const auto &block : _match.blocks)
    {
        const float distance = BlockRay(block, _match.buildingRules[block.kind], _origin, _direction, nearest);
        if (distance < nearest)
        {
            nearest = distance;
            normal = BlockRotation(block, _match.buildingRules[block.kind]) * Vec3(0, 1, 0);
        }
    }
    const Vec3 hit = _origin + _direction * nearest + normal * .1f;
    Block result;
    result.owner = _player.id;
    result.kind = _kind;
    result.rotation = _player.placementRotation;
    result.x = hit.x;
    result.y = hit.y;
    result.z = hit.z;
    result.normal = normal;
    return result;
}
