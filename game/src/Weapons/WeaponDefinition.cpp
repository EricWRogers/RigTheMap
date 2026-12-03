#include <Canis/ConfigHelper.hpp>
#include <Weapons/WeaponDefinition.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN WeaponDefinition
template<> void Canis::EditorExports<WeaponDefinition>::Register(Canis::ScriptConf& weaponDefinitionConfig)
{
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, viewmodel);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, fireSound);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, reloadSound);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, damage);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, fireInterval);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, range);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, magazineSize);
    REGISTER_PROPERTY(weaponDefinitionConfig, WeaponDefinition, reloadSeconds);
}
// CANIS EDITOR EXPORTS END WeaponDefinition
namespace
{
ScriptConf weaponDefinitionConfig;
}

void RegisterWeaponDefinitionScript(App &_app)
{
    Canis::EditorExports<WeaponDefinition>::Register(weaponDefinitionConfig);
    DEFAULT_CONFIG(weaponDefinitionConfig, WeaponDefinition);
    weaponDefinitionConfig.DEFAULT_DRAW_INSPECTOR(WeaponDefinition);
    _app.RegisterScript(weaponDefinitionConfig);
}

DEFAULT_UNREGISTER_SCRIPT(weaponDefinitionConfig, WeaponDefinition)
