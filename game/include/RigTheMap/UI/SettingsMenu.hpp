#pragma once

#include <Canis/Entity.hpp>

namespace Canis
{
class App;
struct UIActionContext;
}

namespace RigTheMap
{
class SettingsMenu : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::SettingsMenu";

    void MasterVolume(const Canis::UIActionContext &_context);
    void MusicVolume(const Canis::UIActionContext &_context);
    void EffectsVolume(const Canis::UIActionContext &_context);
    void FewerLives(const Canis::UIActionContext &_context);
    void MoreLives(const Canis::UIActionContext &_context);
    void FewerPlacements(const Canis::UIActionContext &_context);
    void MorePlacements(const Canis::UIActionContext &_context);
    void ToggleRifle(const Canis::UIActionContext &_context);
    void ToggleSharkLauncher(const Canis::UIActionContext &_context);
    void ToggleHammer(const Canis::UIActionContext &_context);
    void ToggleShotgun(const Canis::UIActionContext &_context);
    void Back(const Canis::UIActionContext &_context);
};

void RegisterSettingsMenuScript(Canis::App &_app);
void UnRegisterSettingsMenuScript(Canis::App &_app);
} // namespace RigTheMap
