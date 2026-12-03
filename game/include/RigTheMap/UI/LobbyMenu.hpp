#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

namespace RigTheMap
{
class LobbyMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::LobbyMenu";

    void ToggleReady(const Canis::UIActionContext &_context);
    void StartMatch(const Canis::UIActionContext &_context);
    void SwitchTeam(const Canis::UIActionContext &_context);
    void Leave(const Canis::UIActionContext &_context);
    void PreviousPlayers(const Canis::UIActionContext &_context);
    void MorePlayers(const Canis::UIActionContext &_context);
};

void RegisterLobbyMenuScript(Canis::App &_app);
void UnRegisterLobbyMenuScript(Canis::App &_app);
} // namespace RigTheMap
