#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Weapons/WeaponVisual.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::WeaponVisual
template<> void Canis::EditorExports<RigTheMap::WeaponVisual>::Register(Canis::ScriptConf& weaponVisualConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, muzzle);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, rightGrip);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, leftGrip);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, firstPersonGrip);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, holdPitch);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, worldScale);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, worldGripOffset);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, worldPitchWeight);
    REGISTER_PROPERTY(weaponVisualConfig, RigTheMap::WeaponVisual, worldHoldRotation);
}
// CANIS EDITOR EXPORTS END RigTheMap::WeaponVisual
namespace RigTheMap
{
namespace
{
ScriptConf weaponVisualConfig;
}

void RegisterWeaponVisualScript(App &_app)
{
    Canis::EditorExports<RigTheMap::WeaponVisual>::Register(weaponVisualConfig);
    DEFAULT_CONFIG(weaponVisualConfig, WeaponVisual);
    weaponVisualConfig.DEFAULT_DRAW_INSPECTOR(WeaponVisual);
    _app.RegisterScript(weaponVisualConfig);
}

DEFAULT_UNREGISTER_SCRIPT(weaponVisualConfig, WeaponVisual)
} // namespace RigTheMap
