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
class SharkView : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::SharkView";

    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle trail;
    CANIS_EDITOR_EXPORT float trailInterval = .035f;
    CANIS_EDITOR_EXPORT float wiggleSpeed = 18.f;
    CANIS_EDITOR_EXPORT float wiggleAngle = .12f;

    void Move(Canis::Vector3 _position, Canis::Vector3 _direction, float _deltaTime);

  private:
    float m_trailCooldown = 0;
    float m_age = 0;
};

void RegisterSharkViewScript(Canis::App &_app);
void UnRegisterSharkViewScript(Canis::App &_app);
} // namespace RigTheMap
