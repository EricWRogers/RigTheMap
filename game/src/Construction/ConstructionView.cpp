#include "../PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <Construction/ConstructionView.hpp>
#include <Effects/EffectEmitter.hpp>
#include <MatchDirector.hpp>
#include <Construction/ConstructionRules.hpp>
#include <Construction/HealthPickup.hpp>
#include <Simulation.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN ConstructionView
template<> void Canis::EditorExports<ConstructionView>::Register(Canis::ScriptConf& constructionViewConfig)
{
    REGISTER_PROPERTY(constructionViewConfig, ConstructionView, placementBurst);
    REGISTER_PROPERTY(constructionViewConfig, ConstructionView, healthPickup);
    REGISTER_PROPERTY(constructionViewConfig, ConstructionView, previewColor);
}
// CANIS EDITOR EXPORTS END ConstructionView
namespace
{
ScriptConf constructionViewConfig;
}

void ConstructionView::Show(const Simulation &_match, const MatchAssets &_assets, const Player *_builder,
                            Vector2 _look, std::uint64_t _generation, NetworkClientId _localClient,
                            NetworkReplicaRole _role)
{
    if (_generation != m_generation)
    {
        m_pieces.Begin(_generation);
        m_pickups.Begin(_generation);
        m_generation = _generation;
        m_previousCount = 0;
    }

    const auto count = _match.blocks.size();
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto id = static_cast<NetworkObjectId>(2 * index + 1);
        const auto &block = _match.blocks[index];
        if (!m_pieces.Find(id))
        {
            auto piece = m_pieces.Spawn(entity.scene, {
                .id = id,
                .prefab = _assets.constructionPieces[block.kind],
                .position = {block.x, block.y, block.z},
                .rotation = BlockRotation(block, _assets.buildingRules[block.kind])
            }, _role, _localClient);
            if (piece && index >= m_previousCount)
                EffectEmitter::Spawn(entity.scene, placementBurst, {block.x, block.y, block.z});
        }
        ShowPickup(id + 1, block, _localClient, _role);
    }
    for (std::size_t index = count; index < m_previousCount; ++index)
    {
        const auto id = static_cast<NetworkObjectId>(2 * index + 1);
        m_pieces.Despawn(id);
        m_pickups.Despawn(id + 1);
    }
    m_previousCount = count;

    if (m_preview.entity)
        m_preview.entity.SetActive(false);
    if (!_builder)
        return;
    auto aim = *_builder;
    aim.input.yaw = _look.x;
    aim.input.pitch = _look.y;
    if (const auto preview = ConstructionRules::Preview(_match, aim))
    {
        ShowPreview(*preview, _assets);
        if (IsPresentationTracing())
            TracePresentation("{\"event\":\"preview\",\"active\":true,\"kind\":" + std::to_string(preview->kind) +
                              ",\"rotation\":" + std::to_string(preview->rotation) + "}");
    }
}

void ConstructionView::ShowPreview(const Block &_block, const MatchAssets &_assets)
{
    if (m_preview.kind != _block.kind || !m_preview.entity)
    {
        if (m_preview.entity)
        {
            m_preview.entity.SetActive(false);
            m_preview.entity.Destroy();
        }
        m_preview.entity = SpawnPrefab(entity.scene, _assets.constructionPieces[_block.kind]);
        m_preview.kind = _block.kind;
    }
    if (!m_preview.entity)
        return;

    auto &transform = m_preview.entity.GetComponent<Transform>();
    transform.position = {_block.x, _block.y + .025f, _block.z};
    transform.rotation = BlockRotation(_block, _assets.buildingRules[_block.kind]);
    if (auto *material = m_preview.entity.TryGetComponent<Material>())
        material->color = previewColor;
    m_preview.entity.SetActive(true);
}

void ConstructionView::ShowPickup(NetworkObjectId _id, const Block &_block, NetworkClientId _localClient,
                                  NetworkReplicaRole _role)
{
    if (_block.kind != 5)
    {
        m_pickups.Despawn(_id);
        return;
    }

    auto pickup = m_pickups.Find(_id);
    if (!_block.pickupAvailable)
    {
        if (auto *script = pickup ? pickup.GetScript<HealthPickup>() : nullptr)
            script->ApplyAvailability(false);
        m_pickups.Despawn(_id);
        return;
    }

    if (!pickup)
        m_pickups.Spawn(entity.scene, {
            .id = _id,
            .prefab = healthPickup,
            .position = {_block.x, _block.y + .3f, _block.z}
        }, _role, _localClient);
}

void RegisterConstructionViewScript(App &_app)
{
    Canis::EditorExports<ConstructionView>::Register(constructionViewConfig);
    DEFAULT_CONFIG(constructionViewConfig, ConstructionView);
    constructionViewConfig.DEFAULT_DRAW_INSPECTOR(ConstructionView);
    _app.RegisterScript(constructionViewConfig);
}

DEFAULT_UNREGISTER_SCRIPT(constructionViewConfig, ConstructionView)
