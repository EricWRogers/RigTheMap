#include <Canis/ConfigHelper.hpp>
#include <Canis/Debug.hpp>
#include <Match/MatchScene.hpp>
#include <Simulation.hpp>
#include <TeamSpawn.hpp>

using namespace Canis;


// CANIS EDITOR EXPORTS BEGIN MatchScene
template<> void Canis::EditorExports<MatchScene>::Register(Canis::ScriptConf& sceneConfig)
{
    REGISTER_PROPERTY(sceneConfig, MatchScene, spawnPoints);
}
// CANIS EDITOR EXPORTS END MatchScene
namespace
{
ScriptConf sceneConfig;
}

void MatchScene::LoadSpawns(Simulation &_match) const
{
    std::array<std::map<int, Vec3>, 2> teams;
    for (auto point : spawnPoints)
    {
        const auto *spawn = point ? point.GetScript<TeamSpawn>() : nullptr;
        const auto *transform = point ? point.TryGetComponent<Transform>() : nullptr;
        if (spawn && transform && spawn->team >= 0 && spawn->team < 2)
            teams[spawn->team].try_emplace(spawn->lane, transform->GetGlobalPosition());
    }

    for (std::size_t team = 0; team < teams.size(); ++team)
    {
        if (teams[team].empty())
        {
            Debug::Error("%s: MatchScene needs a TeamSpawn for team %zu", entity.scene.GetPath().c_str(), team);
            continue;
        }
        auto &positions = _match.spawns[team];
        positions.clear();
        for (const auto &[lane, position] : teams[team])
            positions.push_back(position);
    }
}

void RegisterMatchSceneScript(App &_app)
{
    Canis::EditorExports<MatchScene>::Register(sceneConfig);
    DEFAULT_CONFIG(sceneConfig, MatchScene);
    sceneConfig.DEFAULT_DRAW_INSPECTOR(MatchScene);
    _app.RegisterScript(sceneConfig);
}

DEFAULT_UNREGISTER_SCRIPT(sceneConfig, MatchScene)
