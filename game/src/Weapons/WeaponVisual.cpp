#include <Canis/ConfigHelper.hpp>
#include <Weapons/WeaponVisual.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN WeaponVisual
template<> void Canis::EditorExports<WeaponVisual>::Register(Canis::ScriptConf& weaponVisualConfig)
{
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, muzzle);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, rightGrip);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, leftGrip);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, firstPersonGrip);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, holdPitch);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, worldScale);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, worldGripOffset);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, worldPitchWeight);
    REGISTER_PROPERTY(weaponVisualConfig, WeaponVisual, worldHoldRotation);
}
// CANIS EDITOR EXPORTS END WeaponVisual
namespace
{
ScriptConf weaponVisualConfig;
}

void RegisterWeaponVisualScript(App &_app)
{
    Canis::EditorExports<WeaponVisual>::Register(weaponVisualConfig);
    DEFAULT_CONFIG(weaponVisualConfig, WeaponVisual);
    weaponVisualConfig.DEFAULT_DRAW_INSPECTOR(WeaponVisual);
    _app.RegisterScript(weaponVisualConfig);
}

DEFAULT_UNREGISTER_SCRIPT(weaponVisualConfig, WeaponVisual)
