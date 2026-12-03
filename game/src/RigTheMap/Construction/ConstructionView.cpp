#include "../PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Construction/ConstructionView.hpp>
#include <RigTheMap/EffectEmitter.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Simulation.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::ConstructionView
template<> void Canis::EditorExports<RigTheMap::ConstructionView>::Register(Canis::ScriptConf& constructionViewConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(constructionViewConfig, RigTheMap::ConstructionView, placementBurst);
    REGISTER_PROPERTY(constructionViewConfig, RigTheMap::ConstructionView, healthPickup);
    REGISTER_PROPERTY(constructionViewConfig, RigTheMap::ConstructionView, previewColor);
}
// CANIS EDITOR EXPORTS END RigTheMap::ConstructionView
namespace RigTheMap
{
namespace
{
ScriptConf constructionViewConfig;
}

void ConstructionView::Show(const Simulation &_match, const MatchAssets &_assets, const Player *_builder,
                            Vector2 _look, float _deltaTime)
{
    m_animationTime += _deltaTime;
    const auto count = _match.blocks.size();
    m_pieces.resize(Max(m_pieces.size(), count));
    m_pickups.resize(m_pieces.size());
    for (std::size_t index = 0; index < m_pieces.size(); ++index)
    {
        auto &piece = m_pieces[index];
        const auto *block = index < count ? &_match.blocks[index] : nullptr;
        if (block)
        {
            ShowPiece(piece, *block, _assets, false);
            if (index >= m_previousCount)
                EffectEmitter::Spawn(entity.scene, placementBurst, {block->x, block->y, block->z});
        }
        else if (piece.entity)
            piece.entity.SetActive(false);
        ShowPickup(m_pickups[index], block);
    }
    m_previousCount = count;

    if (m_preview.entity)
        m_preview.entity.SetActive(false);
    if (!_builder)
        return;
    auto aim = *_builder;
    aim.input.yaw = _look.x;
    aim.input.pitch = _look.y;
    if (const auto preview = _match.PreviewPlacement(aim))
    {
        ShowPiece(m_preview, *preview, _assets, true);
        if (IsPresentationTracing())
            TracePresentation("{\"event\":\"preview\",\"active\":true,\"kind\":" + std::to_string(preview->kind) +
                              ",\"rotation\":" + std::to_string(preview->rotation) + "}");
    }
}

void ConstructionView::ShowPiece(Piece &_piece, const Block &_block, const MatchAssets &_assets, bool _preview)
{
    if (_piece.kind != _block.kind || !_piece.entity)
    {
        if (_piece.entity)
        {
            _piece.entity.SetActive(false);
            _piece.entity.Destroy();
        }
        _piece.entity = SpawnPrefab(entity.scene, _assets.constructionPieces[_block.kind]);
        _piece.kind = _block.kind;
    }
    if (!_piece.entity)
        return;

    auto &transform = _piece.entity.GetComponent<Transform>();
    transform.position = {_block.x, _block.y + (_preview ? .025f : 0.f), _block.z};
    transform.rotation = BlockRotation(_block, _assets.buildingRules[_block.kind]);
    if (_preview)
        if (auto *material = _piece.entity.TryGetComponent<Material>())
            material->color = previewColor;
    _piece.entity.SetActive(true);
}

void ConstructionView::ShowPickup(Entity &_pickup, const Block *_block)
{
    const bool available = _block && _block->kind == 5 && _block->pickupAvailable;
    if (available && !_pickup)
        _pickup = SpawnPrefab(entity.scene, healthPickup);
    if (!_pickup)
        return;
    _pickup.SetActive(available);
    if (!available)
        return;

    auto &transform = _pickup.GetComponent<Transform>();
    transform.position = {_block->x, _block->y + .3f + Sin(m_animationTime * 2) * .06f, _block->z};
    transform.rotation = AngleAxis(m_animationTime, {0, 1, 0});
}

void RegisterConstructionViewScript(App &_app)
{
    Canis::EditorExports<RigTheMap::ConstructionView>::Register(constructionViewConfig);
    DEFAULT_CONFIG(constructionViewConfig, ConstructionView);
    constructionViewConfig.DEFAULT_DRAW_INSPECTOR(ConstructionView);
    _app.RegisterScript(constructionViewConfig);
}

DEFAULT_UNREGISTER_SCRIPT(constructionViewConfig, ConstructionView)
} // namespace RigTheMap
