#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/UI/MenuFrame.hpp>
#include <string_view>

namespace Canis { class App; }

namespace RigTheMap
{
class MenuButton : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MenuButton";

    CANIS_EDITOR_EXPORT std::string row;
    CANIS_EDITOR_EXPORT Canis::Entity caption = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity focus = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity knob = nullptr;

    void Show(const MenuOption *_option, std::string_view _focusedRow);
    float VolumeAt(Canis::Vector2 _pointerPosition) const;
};

void RegisterMenuButtonScript(Canis::App &_app);
void UnRegisterMenuButtonScript(Canis::App &_app);
} // namespace RigTheMap
