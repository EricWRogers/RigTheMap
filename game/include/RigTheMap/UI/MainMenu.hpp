#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

namespace RigTheMap
{
class MainMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MainMenu";

    void PlayLocal(const Canis::UIActionContext &_context);
    void CreateGame(const Canis::UIActionContext &_context);
    void JoinGame(const Canis::UIActionContext &_context);
    void OpenSettings(const Canis::UIActionContext &_context);
    void ChooseMap(const Canis::UIActionContext &_context);
    void Quit(const Canis::UIActionContext &_context);
};

void RegisterMainMenuScript(Canis::App &_app);
void UnRegisterMainMenuScript(Canis::App &_app);
} // namespace RigTheMap
