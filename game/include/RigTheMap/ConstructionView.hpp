#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>
#include <vector>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class Simulation;
struct Block;
struct MatchAssets;
struct Player;

class ConstructionView : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::ConstructionView";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle placementBurst;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle healthPickup;
    CANIS_EDITOR_EXPORT Canis::Color previewColor{.2f, 1.f, .7f, .55f};

    void Show(const Simulation &_match, const MatchAssets &_assets, const Player *_builder,
              Canis::Vector2 _look, float _deltaTime);

  private:
    struct Piece
    {
        Canis::Entity entity = nullptr;
        int kind = -1;
    };

    std::vector<Piece> m_pieces;
    std::vector<Canis::Entity> m_pickups;
    Piece m_preview;
    std::size_t m_previousCount = 0;
    float m_animationTime = 0;

    void ShowPiece(Piece &_piece, const Block &_block, const MatchAssets &_assets, bool _preview);
    void ShowPickup(Canis::Entity &_pickup, const Block *_block);
};

void RegisterConstructionViewScript(Canis::App &_app);
void UnRegisterConstructionViewScript(Canis::App &_app);
} // namespace RigTheMap
