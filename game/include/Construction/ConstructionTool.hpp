#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>
#include <Canis/Signal.hpp>
#include <string>

namespace Canis
{
class App;
}

class Simulation;
struct Player;
struct PlayerInput;

class ConstructionTool : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "ConstructionTool";
    CANIS_EDITOR_EXPORT float noticeSeconds = 1.5f;
    Canis::Signal<int> scrollRequested;
    Canis::Signal<int> rotationRequested;
    Canis::Signal<> placementRequested;

    void Update(float _deltaTime) override;
    void ReadInput(const PlayerInput &_input, const Simulation &_match, const Player &_player,
                   Canis::Vector2 _aim);
    const std::string &Notice() const { return m_notice; }

  private:
    std::string m_notice;
    float m_noticeTime = 0.f;
    const char *PlacementProblem(const Simulation &_match, const Player &_player, Canis::Vector2 _aim) const;
};

void RegisterConstructionToolScript(Canis::App &_app);
void UnRegisterConstructionToolScript(Canis::App &_app);
