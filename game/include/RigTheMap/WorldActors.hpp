#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <cstdint>
#include <map>
#include <vector>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class Simulation;
class PlayerMotion;
struct PlayerPose;
struct Player;
struct MatchAssets;

class WorldActors : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::WorldActors";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle avatar;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle sharkProjectile;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle deathBurst;
    void Show(const Simulation &_match, const MatchAssets &_assets, std::uint32_t _localPlayer, float _deltaTime, const PlayerMotion *_motion);
    void BeginSwing(std::uint32_t _player, float _cooldown);
    Canis::Entity Muzzle(std::uint32_t _player, int _slot) const;

  private:
    struct Avatar
    {
        Canis::Entity entity = nullptr;
        bool alive = false;
    };

    std::map<std::uint32_t, Avatar> m_avatars;
    std::vector<Canis::Entity> m_sharks;
    void ShowAvatar(Avatar &_view, const Player &_player, const PlayerPose &_visual, const MatchAssets &_assets,
                    bool _local, float _deltaTime);
};

void RegisterWorldActorsScript(Canis::App &_app);
void UnRegisterWorldActorsScript(Canis::App &_app);
} // namespace RigTheMap
