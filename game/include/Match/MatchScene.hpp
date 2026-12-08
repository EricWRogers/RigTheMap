#pragma once

#include <Canis/Entity.hpp>
#include <vector>

namespace Canis { class App; }
class Simulation;

class MatchScene : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "MatchScene";

    CANIS_EDITOR_EXPORT std::vector<Canis::Entity> spawnPoints;

    void LoadSpawns(Simulation &_match) const;
};

void RegisterMatchSceneScript(Canis::App &_app);
void UnRegisterMatchSceneScript(Canis::App &_app);
