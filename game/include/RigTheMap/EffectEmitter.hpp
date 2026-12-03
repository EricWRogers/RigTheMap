#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class EffectEmitter : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::EffectEmitter";
    CANIS_EDITOR_EXPORT Canis::TextureAssetHandle sprite;
    void Ready() override;

    static void Spawn(Canis::Scene &_scene, const Canis::SceneAssetHandle &_prefab,
                      Canis::Vector3 _position, Canis::Quaternion _rotation = Canis::Quaternion(1, 0, 0, 0));
};

void RegisterEffectEmitterScript(Canis::App &_app);
void UnRegisterEffectEmitterScript(Canis::App &_app);
} // namespace RigTheMap
