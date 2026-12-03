#pragma once

#include <Canis/Entity.hpp>
#include <RigTheMap/MenuFrame.hpp>

namespace Canis { class App; }

namespace RigTheMap
{
class MenuPage : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::MenuPage";

    CANIS_EDITOR_EXPORT Canis::Entity title = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity status = nullptr;
    CANIS_EDITOR_EXPORT Canis::Entity detail = nullptr;
    CANIS_EDITOR_EXPORT std::vector<Canis::Entity> buttons;

    void Show(const MenuFrame &_frame);
    MenuSelection Consume();
};

void RegisterMenuPageScript(Canis::App &_app);
void UnRegisterMenuPageScript(Canis::App &_app);
} // namespace RigTheMap
