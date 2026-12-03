#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/MenuFrame.hpp>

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
    CANIS_EDITOR_EXPORT Canis::Entity utility = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity scoreboard = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity scores = nullptr;

    void Show(const Simulation &_match, const MenuFrame &_frame, bool _visible);
    MenuSelection ConsumeAction() const;

  private:
    Canis::Entity m_page = nullptr;
    Canis::Entity PageFor(MenuScreen _screen) const;
    void ShowScores(const Simulation &_match);
};

void RegisterMatchMenuScript(Canis::App &_app);
void UnRegisterMatchMenuScript(Canis::App &_app);
} // namespace RigTheMap
