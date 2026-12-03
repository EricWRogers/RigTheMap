#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>

namespace Canis { class App; }

namespace RigTheMap
{
class WeaponVisual : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::WeaponVisual";

    CANIS_EDITOR_EXPORT Canis::Entity muzzle = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity rightGrip = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity leftGrip = nullptr;
    CANIS_EDITOR_EXPORT Canis::Vector3 firstPersonGrip{.30f, -.33f, -.50f};
    CANIS_EDITOR_EXPORT float holdPitch = 0.f;
    CANIS_EDITOR_EXPORT float worldScale = 1.f;
    CANIS_EDITOR_EXPORT Canis::Vector3 worldGripOffset{0};
    CANIS_EDITOR_EXPORT float worldPitchWeight = 1.f;
    CANIS_EDITOR_EXPORT Canis::Quaternion worldHoldRotation{1, 0, 0, 0};
};

void RegisterWeaponVisualScript(Canis::App &_app);
void UnRegisterWeaponVisualScript(Canis::App &_app);
} // namespace RigTheMap
