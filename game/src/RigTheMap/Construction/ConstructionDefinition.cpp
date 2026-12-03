#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Construction/ConstructionDefinition.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::ConstructionDefinition
template<> void Canis::EditorExports<RigTheMap::ConstructionDefinition>::Register(Canis::ScriptConf& constructionDefinitionConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(constructionDefinitionConfig, RigTheMap::ConstructionDefinition, prefab);
    REGISTER_PROPERTY(constructionDefinitionConfig, RigTheMap::ConstructionDefinition, halfSize);
    REGISTER_PROPERTY(constructionDefinitionConfig, RigTheMap::ConstructionDefinition, center);
    REGISTER_PROPERTY(constructionDefinitionConfig, RigTheMap::ConstructionDefinition, rotatesToSurface);
    REGISTER_PROPERTY(constructionDefinitionConfig, RigTheMap::ConstructionDefinition, solid);
}
// CANIS EDITOR EXPORTS END RigTheMap::ConstructionDefinition
namespace RigTheMap
{
namespace
{
ScriptConf constructionDefinitionConfig;
}

void RegisterConstructionDefinitionScript(App &_app)
{
    Canis::EditorExports<RigTheMap::ConstructionDefinition>::Register(constructionDefinitionConfig);
    DEFAULT_CONFIG(constructionDefinitionConfig, ConstructionDefinition);
    constructionDefinitionConfig.DEFAULT_DRAW_INSPECTOR(ConstructionDefinition);
    _app.RegisterScript(constructionDefinitionConfig);
}

DEFAULT_UNREGISTER_SCRIPT(constructionDefinitionConfig, ConstructionDefinition)
} // namespace RigTheMap
