#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

namespace RigTheMap
{
class ConnectionMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::ConnectionMenu";

    void CreateLanLobby(const Canis::UIActionContext &_context);
    void JoinByAddress(const Canis::UIActionContext &_context);
    void CreateRelayLobby(const Canis::UIActionContext &_context);
    void JoinWithCode(const Canis::UIActionContext &_context);
    void Connect(const Canis::UIActionContext &_context);
    void BackToConnectionModes(const Canis::UIActionContext &_context);
    void BackToMainMenu(const Canis::UIActionContext &_context);
};

void RegisterConnectionMenuScript(Canis::App &_app);
void UnRegisterConnectionMenuScript(Canis::App &_app);
} // namespace RigTheMap
