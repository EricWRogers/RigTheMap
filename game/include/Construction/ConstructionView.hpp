#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>
#include <Canis/NetworkPrefabSet.hpp>

namespace Canis
{
class App;
}

class Simulation;
struct Block;
struct MatchAssets;
struct Player;

class ConstructionView : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "ConstructionView";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle placementBurst;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle healthPickup;
    CANIS_EDITOR_EXPORT Canis::Color previewColor{.2f, 1.f, .7f, .55f};

    void Show(const Simulation &_match, const MatchAssets &_assets, const Player *_builder,
              Canis::Vector2 _look, std::uint64_t _generation,
              Canis::NetworkClientId _localClient, Canis::NetworkReplicaRole _role);

  private:
    struct Piece
    {
        Canis::Entity entity = nullptr;
        int kind = -1;
    };

    Canis::NetworkPrefabSet m_pieces;
    Canis::NetworkPrefabSet m_pickups;
    Piece m_preview;
    std::uint64_t m_generation = 0;
    std::size_t m_previousCount = 0;

    void ShowPreview(const Block &_block, const MatchAssets &_assets);
    void ShowPickup(Canis::NetworkObjectId _id, const Block &_block, Canis::NetworkClientId _localClient,
                    Canis::NetworkReplicaRole _role);
};

void RegisterConstructionViewScript(Canis::App &_app);
void UnRegisterConstructionViewScript(Canis::App &_app);
