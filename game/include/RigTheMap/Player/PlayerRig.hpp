#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class PlayerRig : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::PlayerRig";
    CANIS_EDITOR_EXPORT Canis::Entity camera = nullptr;
    CANIS_EDITOR_EXPORT float eyeHeight = 1.5f;
    void Aim(const Canis::Vector3 *_feet, Canis::Vector2 _look);
};

void RegisterPlayerRigScript(Canis::App &_app);
void UnRegisterPlayerRigScript(Canis::App &_app);
} // namespace RigTheMap
