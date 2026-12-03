#include "PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Player/AvatarPose.hpp>
#include <RigTheMap/Weapons/AvatarWeapon.hpp>
#include <RigTheMap/EffectEmitter.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Player/PlayerMotion.hpp>
#include <RigTheMap/Weapons/SharkView.hpp>
#include <RigTheMap/Simulation.hpp>
#include <RigTheMap/WorldActors.hpp>
#include <sstream>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::WorldActors
template<> void Canis::EditorExports<RigTheMap::WorldActors>::Register(Canis::ScriptConf& worldActorsConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(worldActorsConfig, RigTheMap::WorldActors, avatar);
    REGISTER_PROPERTY(worldActorsConfig, RigTheMap::WorldActors, sharkProjectile);
    REGISTER_PROPERTY(worldActorsConfig, RigTheMap::WorldActors, deathBurst);
}
// CANIS EDITOR EXPORTS END RigTheMap::WorldActors
namespace RigTheMap
{
namespace
{
ScriptConf worldActorsConfig;
}

void WorldActors::Show(const Simulation &_match, const MatchAssets &_assets, std::uint32_t _localPlayer, float _deltaTime,
                       const PlayerMotion *_motion)
{
    for (auto &[id, view] : m_avatars)
        if (view.entity && !_match.players.contains(id))
            view.entity.SetActive(false);
    for (const auto &[id, player] : _match.players)
    {
        const auto visual = _motion ? _motion->Sample(player, _match.phase, _match.round, false)
                                    : PlayerPose{player.position, player.input, player.grounded};
        ShowAvatar(m_avatars[id], player, visual, _assets, id == _localPlayer, _deltaTime);
    }

    while (m_sharks.size() < _match.projectiles.size())
        m_sharks.push_back(SpawnPrefab(entity.scene, sharkProjectile));
    for (std::size_t index = 0; index < m_sharks.size(); ++index)
    {
        auto shark = m_sharks[index];
        if (!shark)
            continue;
        const bool active = index < _match.projectiles.size();
        shark.SetActive(active);
        if (!active)
            continue;
        if (auto *view = shark.GetScript<SharkView>())
        {
            const auto &projectile = _match.projectiles[index];
            view->Move(projectile.position, projectile.direction, _deltaTime);
        }
        TracePresentation("{\"event\":\"shark_projectile\",\"active\":true}");
    }
}

void WorldActors::BeginSwing(std::uint32_t _player, float _cooldown)
{
    const auto avatar = m_avatars.find(_player);
    if (avatar == m_avatars.end() || !avatar->second.entity || !avatar->second.entity.IsActive())
        return;
    if (auto *weapon = avatar->second.entity.GetScript<AvatarWeapon>())
        weapon->BeginSwing(_cooldown);
}

Entity WorldActors::Muzzle(std::uint32_t _player, int _slot) const
{
    const auto avatar = m_avatars.find(_player);
    if (avatar == m_avatars.end() || !avatar->second.entity || !avatar->second.entity.IsActive())
        return nullptr;
    const auto *weapon = avatar->second.entity.GetScript<AvatarWeapon>();
    return weapon ? weapon->Muzzle(_slot) : Entity(nullptr);
}

void WorldActors::ShowAvatar(Avatar &_view, const Player &_player, const PlayerPose &_visual,
                             const MatchAssets &_assets, bool _local, float _deltaTime)
{
    if (!_view.entity)
        _view.entity = SpawnPrefab(entity.scene, avatar);
    if (!_view.entity)
        return;
    const bool alive = _player.health > 0;
    if (_view.alive && !alive)
        EffectEmitter::Spawn(entity.scene, deathBurst, _player.position + Vector3(0, 1, 0));
    _view.alive = alive;
    _view.entity.SetActive(!_local && alive);

    _view.entity.GetComponent<Material>().color =
        _player.team == 0 ? Color(.94f, .97f, 1, 1) : Color(.94f, 1, .95f, 1);

    auto &transform = _view.entity.GetComponent<Transform>();
    transform.position = _visual.position + Vector3(0, .95f, 0);
    transform.rotation = AngleAxis(-_visual.input.yaw, {0, 1, 0});
    if (!_local && alive)
        if (auto *weapon = _view.entity.GetScript<AvatarWeapon>())
        {
            weapon->Equip(_player.selected, _assets.weaponLoadout[_player.selected]);
            if (auto *pose = _view.entity.GetScript<AvatarPose>())
                pose->Show(_player, _visual, *weapon, _deltaTime);
        }
    if (IsPresentationTracing())
    {
        const auto &p = _visual.position;
        std::ostringstream trace;
        trace << "{\"event\":\"cat_pose\",\"active\":" << (_view.entity.Active() ? "true" : "false")
              << ",\"model\":" << _view.entity.GetComponent<Model>().modelId
              << ",\"player\":" << _player.id << ",\"position\":[" << p.x << ',' << p.y << ',' << p.z << "]}";
        TracePresentation(trace.str());
    }
}

void RegisterWorldActorsScript(App &_app)
{
    Canis::EditorExports<RigTheMap::WorldActors>::Register(worldActorsConfig);
    DEFAULT_CONFIG(worldActorsConfig, WorldActors);
    worldActorsConfig.DEFAULT_DRAW_INSPECTOR(WorldActors);
    _app.RegisterScript(worldActorsConfig);
}

DEFAULT_UNREGISTER_SCRIPT(worldActorsConfig, WorldActors)
} // namespace RigTheMap
