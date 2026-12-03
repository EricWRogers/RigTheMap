#include <Canis/ConfigHelper.hpp>
#include <Construction/ConstructionDefinition.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN ConstructionDefinition
template<> void Canis::EditorExports<ConstructionDefinition>::Register(Canis::ScriptConf& constructionDefinitionConfig)
{
    REGISTER_PROPERTY(constructionDefinitionConfig, ConstructionDefinition, prefab);
    REGISTER_PROPERTY(constructionDefinitionConfig, ConstructionDefinition, halfSize);
    REGISTER_PROPERTY(constructionDefinitionConfig, ConstructionDefinition, center);
    REGISTER_PROPERTY(constructionDefinitionConfig, ConstructionDefinition, rotatesToSurface);
    REGISTER_PROPERTY(constructionDefinitionConfig, ConstructionDefinition, solid);
}
// CANIS EDITOR EXPORTS END ConstructionDefinition
namespace
{
ScriptConf constructionDefinitionConfig;
}

void RegisterConstructionDefinitionScript(App &_app)
{
    Canis::EditorExports<ConstructionDefinition>::Register(constructionDefinitionConfig);
    DEFAULT_CONFIG(constructionDefinitionConfig, ConstructionDefinition);
    constructionDefinitionConfig.DEFAULT_DRAW_INSPECTOR(ConstructionDefinition);
    _app.RegisterScript(constructionDefinitionConfig);
}

DEFAULT_UNREGISTER_SCRIPT(constructionDefinitionConfig, ConstructionDefinition)
