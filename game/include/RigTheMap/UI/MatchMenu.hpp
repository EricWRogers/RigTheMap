#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/UI/MenuFrame.hpp>
#include <string_view>

namespace Canis { class App; }

namespace RigTheMap
{
class Simulation;

class MatchMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MatchMenu";

    CANIS_EDITOR_EXPORT Canis::Entity main = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity settings = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity levelSelect = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity lobby = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity createGame = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity joinGame = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity hostLan = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity joinLan = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity hostRelay = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity joinRelay = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity pause = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity hostPause = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity results = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity hostResults = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity practiceResults = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity scoreboard = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity scores = nullptr;

    void Show(const Simulation &_match, const MenuFrame &_frame, bool _visible);
    void Activate(std::string_view _row, std::string_view _direction);

  private:
    Canis::Entity m_page = nullptr;
    Canis::Entity PageFor(const MenuFrame &_frame) const;
    void ShowScores(const Simulation &_match);
};

void RegisterMatchMenuScript(Canis::App &_app);
void UnRegisterMatchMenuScript(Canis::App &_app);
} // namespace RigTheMap
