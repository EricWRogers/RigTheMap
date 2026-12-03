#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

class PauseMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "PauseMenu";

    void Resume(const Canis::UIActionContext &_context);
    void RestartPractice(const Canis::UIActionContext &_context);
    void ReturnToLobby(const Canis::UIActionContext &_context);
    void LeaveMatch(const Canis::UIActionContext &_context);
    void BackFromMapSelection(const Canis::UIActionContext &_context);
};

void RegisterPauseMenuScript(Canis::App &_app);
void UnRegisterPauseMenuScript(Canis::App &_app);
