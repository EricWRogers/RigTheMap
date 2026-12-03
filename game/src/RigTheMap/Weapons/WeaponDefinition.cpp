#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Weapons/WeaponDefinition.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::WeaponDefinition
template<> void Canis::EditorExports<RigTheMap::WeaponDefinition>::Register(Canis::ScriptConf& weaponDefinitionConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, viewmodel);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, fireSound);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, reloadSound);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, damage);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, fireInterval);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, range);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, magazineSize);
    REGISTER_PROPERTY(weaponDefinitionConfig, RigTheMap::WeaponDefinition, reloadSeconds);
}
// CANIS EDITOR EXPORTS END RigTheMap::WeaponDefinition
namespace RigTheMap
{
namespace
{
ScriptConf weaponDefinitionConfig;
}

void RegisterWeaponDefinitionScript(App &_app)
{
    Canis::EditorExports<RigTheMap::WeaponDefinition>::Register(weaponDefinitionConfig);
    DEFAULT_CONFIG(weaponDefinitionConfig, WeaponDefinition);
    weaponDefinitionConfig.DEFAULT_DRAW_INSPECTOR(WeaponDefinition);
    _app.RegisterScript(weaponDefinitionConfig);
}

DEFAULT_UNREGISTER_SCRIPT(weaponDefinitionConfig, WeaponDefinition)
} // namespace RigTheMap
