#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>

namespace Canis
{
class App;
}

namespace RigTheMap
{
class Simulation;
struct Player;

class ConstructionTool : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::ConstructionTool";
    CANIS_EDITOR_EXPORT float noticeSeconds = 1.5f;
    const char *PlacementProblem(const Simulation &_match, const Player &_player, Canis::Vector2 _aim) const;
};

void RegisterConstructionToolScript(Canis::App &_app);
void UnRegisterConstructionToolScript(Canis::App &_app);
} // namespace RigTheMap
