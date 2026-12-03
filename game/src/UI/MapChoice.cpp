#include <Canis/AssetManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <UI/MapChoice.hpp>
#include <Runtime.hpp>

using namespace Canis;


// CANIS EDITOR EXPORTS BEGIN MapChoice
template<> void Canis::EditorExports<MapChoice>::Register(Canis::ScriptConf& mapChoiceConfig)
{
    REGISTER_PROPERTY(mapChoiceConfig, MapChoice, map);
}
// CANIS EDITOR EXPORTS END MapChoice
namespace
{
ScriptConf mapChoiceConfig;
}

void MapChoice::SelectMap(const UIActionContext &_context)
{
    if (auto *game = Runtime::ForMenuAction(_context))
    {
        const auto path = AssetManager::ResolvePath(map);
        if (!path.empty())
            for (int index = 0; index < mapCount; ++index)
                if (game->MapPath(index) == path)
                {
                    game->SelectMap(index);
                    break;
                }
    }
}

void RegisterMapChoiceScript(App &_app)
{
    mapChoiceConfig = {};
    Canis::EditorExports<MapChoice>::Register(mapChoiceConfig);
    DEFAULT_CONFIG(mapChoiceConfig, MapChoice);
    RegisterUIAction(mapChoiceConfig, "Select Map", &MapChoice::SelectMap);
    mapChoiceConfig.DEFAULT_DRAW_INSPECTOR(MapChoice);
    _app.RegisterScript(mapChoiceConfig);
}

DEFAULT_UNREGISTER_SCRIPT(mapChoiceConfig, MapChoice)
