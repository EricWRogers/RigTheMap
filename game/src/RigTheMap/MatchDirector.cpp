#include <Canis/AssetManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Debug.hpp>
#include <RigTheMap/Construction/Construction.hpp>
#include <RigTheMap/Construction/ConstructionDefinition.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Weapons/WeaponDefinition.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::MatchDirector
template<> void Canis::EditorExports<RigTheMap::MatchDirector>::Register(Canis::ScriptConf& matchDirectorConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, mainMenu);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, lobby);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, player);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, hud);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, menu);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, menuMusic);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, countdownSound);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, maps);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, constructionDefinitions);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, weaponDefinitions);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, walkSpeed);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, sprintSpeed);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, gravity);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, jumpHeight);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, lives);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, placements);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, buildSeconds);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, respawnSeconds);
    REGISTER_PROPERTY(matchDirectorConfig, RigTheMap::MatchDirector, relayAddress);
}
// CANIS EDITOR EXPORTS END RigTheMap::MatchDirector
namespace RigTheMap
{
namespace
{
ScriptConf matchDirectorConfig;
}

bool MatchDirector::ReadAssets(MatchAssets &_assets) const
{
    const std::pair<const char *, const SceneAssetHandle *> fields[] = {
        {"mainMenu", &mainMenu},
        {"lobby", &lobby},
        {"player", &player},
        {"hud", &hud},
        {"menu", &menu},
    };
    bool complete = true;
    for (const auto &[field, handle] : fields)
    {
        if (AssetManager::ResolvePath(*handle).empty())
        {
            Debug::Error("%s: MatchDirector.%s needs a scene or prefab",
                                entity.scene.GetPath().c_str(), field);
            complete = false;
        }
    }
    if (maps.size() != mapCount || constructionDefinitions.size() != buildings.size() ||
        weaponDefinitions.size() != weapons.size())
    {
        Debug::Error("MatchDirector needs all map, construction, and weapon slots assigned");
        return false;
    }

    _assets.mainMenu = mainMenu;
    _assets.lobby = lobby;
    _assets.player = player;
    _assets.hud = hud;
    _assets.menu = menu;
    _assets.menuMusic = menuMusic;
    _assets.countdownSound = countdownSound;
    _assets.maps = maps;
    _assets.constructionPieces.clear();
    for (std::size_t slot = 0; slot < constructionDefinitions.size(); ++slot)
    {
        auto reference = constructionDefinitions[slot];
        const auto *item = reference ? reference.GetScript<ConstructionDefinition>() : nullptr;
        if (!item || AssetManager::ResolvePath(item->prefab).empty())
        {
            Debug::Error("MatchDirector.constructionDefinitions[%zu] needs a construction prefab",
                                slot);
            return false;
        }
        _assets.constructionPieces.push_back(item->prefab);
        auto &rules = _assets.buildingRules[slot];
        rules.halfSize = Max(item->halfSize, Vector3(.001f));
        rules.center = item->center;
        rules.rotatesToSurface = item->rotatesToSurface;
        rules.solid = item->solid;
    }
    _assets.movement = {walkSpeed, sprintSpeed, gravity, jumpHeight};
    _assets.rules = {Clamp(lives, 1, RulesConfig::maxLives),
                     Clamp(placements, 1, RulesConfig::maxBuilds),
                     Clamp(buildSeconds, 1.f, 120.f), Clamp(respawnSeconds, 0.f, 30.f)};

    for (std::size_t slot = 0; slot < weaponDefinitions.size(); ++slot)
    {
        auto reference = weaponDefinitions[slot];
        const auto *definition = reference ? reference.GetScript<WeaponDefinition>() : nullptr;
        if (!definition || AssetManager::ResolvePath(definition->viewmodel).empty())
        {
            Debug::Error(
                "MatchDirector.weaponDefinitions[%zu] needs a WeaponDefinition with a viewmodel", slot);
            complete = false;
            continue;
        }
        _assets.weaponLoadout[slot] = {definition->viewmodel,
                                       definition->fireSound,
                                       definition->reloadSound,
                                       {weapons[slot].name, Clamp(definition->damage, 0.f, 1000.f),
                                        Clamp(definition->fireInterval, .01f, 30.f),
                                        Clamp(definition->range, .1f, 1000.f),
                                        Clamp(definition->magazineSize, 0, 1000),
                                        Clamp(definition->reloadSeconds, 0.f, 30.f)}};
    }
    return complete;
}

void RegisterMatchDirectorScript(App &_app)
{
    Canis::EditorExports<RigTheMap::MatchDirector>::Register(matchDirectorConfig);
    DEFAULT_CONFIG(matchDirectorConfig, MatchDirector);
    matchDirectorConfig.DEFAULT_DRAW_INSPECTOR(MatchDirector);
    _app.RegisterScript(matchDirectorConfig);
}

DEFAULT_UNREGISTER_SCRIPT(matchDirectorConfig, MatchDirector)

} // namespace RigTheMap
