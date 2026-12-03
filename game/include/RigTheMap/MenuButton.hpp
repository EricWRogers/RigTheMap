#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/MenuFrame.hpp>

namespace Canis { class App; }

namespace RigTheMap
{
class MenuButton : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MenuButton";

    CANIS_EDITOR_EXPORT int action = -1;
    CANIS_EDITOR_EXPORT Canis::Entity caption = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity focus = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity knob = nullptr;

    void Show(const MenuOption *_option, int _focusedAction);
    MenuSelection Consume();

  private:
    int m_action = -1;
};

void RegisterMenuButtonScript(Canis::App &_app);
void UnRegisterMenuButtonScript(Canis::App &_app);
} // namespace RigTheMap
