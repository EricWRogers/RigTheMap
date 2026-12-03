#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Math.hpp>
#include <functional>

namespace Canis
{
class App;
}

namespace RigTheMap
{
struct PlayerInput
{
    Canis::Vector2 move{0}, mouse{0}, stick{0};
    bool fire = false, place = false, sprint = false, jump = false;
    bool reload = false, primary = false, secondary = false;
    int selection = 0, rotation = 0;
};

class PlayerController : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::PlayerController";
    CANIS_EDITOR_EXPORT float mouseSensitivity = .0025f;
    CANIS_EDITOR_EXPORT float stickSpeed = 2.8f;
    CANIS_EDITOR_EXPORT float pitchLimit = 1.48353f;

    Canis::ScriptUpdatePhase UpdatePhase() const override
    {
        return Canis::ScriptUpdatePhase::Input;
    }
    void Update(float _deltaTime) override;
    bool UsesFixedUpdate() const override
    {
        return bool(m_step);
    }
    void FixedUpdate(float _deltaTime) override;
    void SetFixedStep(std::function<void(float)> _step);
    const PlayerInput &Input() const
    {
        return m_input;
    }
    Canis::Vector2 ApplyLook(Canis::Vector2 _look, float _deltaTime) const;

  private:
    PlayerInput m_input;
    bool m_triggerDown = false;
    std::function<void(float)> m_step;
};

void RegisterPlayerControllerScript(Canis::App &_app);
void UnRegisterPlayerControllerScript(Canis::App &_app);
} // namespace RigTheMap
