#include "PresentationSupport.hpp"

#include <Canis/AssetManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/VFX/Particles.hpp>
#include <RigTheMap/EffectEmitter.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::EffectEmitter
template<> void Canis::EditorExports<RigTheMap::EffectEmitter>::Register(Canis::ScriptConf& effectEmitterConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(effectEmitterConfig, RigTheMap::EffectEmitter, sprite);
}
// CANIS EDITOR EXPORTS END RigTheMap::EffectEmitter
namespace RigTheMap
{
namespace
{
ScriptConf effectEmitterConfig;
}

void EffectEmitter::Ready()
{
    auto *particles = entity.TryGetComponent<ParticleEmitter>();
    const auto path = AssetManager::ResolvePath(sprite);
    if (!particles || path.empty())
    {
        Debug::Error("%s: EffectEmitter needs a particle emitter and a sprite",
                            entity.GetName().c_str());
        entity.Destroy();
        return;
    }
    particles->spriteTexturePath = path;
    particles->Play();
    if (IsPresentationTracing())
        TracePresentation("{\"event\":\"effect_ready\",\"name\":\"" + entity.GetName() + "\"}");
}

void EffectEmitter::Spawn(Scene &_scene, const SceneAssetHandle &_prefab,
                          Vector3 _position, Quaternion _rotation)
{
    if (_prefab.Empty())
        return;
    auto effect = SpawnPrefab(_scene, _prefab, false);
    if (effect)
    {
        auto &transform = effect.GetComponent<Transform>();
        transform.position = _position;
        transform.rotation = _rotation;
    }
}

void RegisterEffectEmitterScript(App &_app)
{
    Canis::EditorExports<RigTheMap::EffectEmitter>::Register(effectEmitterConfig);
    DEFAULT_CONFIG(effectEmitterConfig, EffectEmitter);
    effectEmitterConfig.DEFAULT_DRAW_INSPECTOR(EffectEmitter);
    _app.RegisterScript(effectEmitterConfig);
}
DEFAULT_UNREGISTER_SCRIPT(effectEmitterConfig, EffectEmitter)
} // namespace RigTheMap
