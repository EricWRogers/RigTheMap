#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <InputActions.generated.hpp>
#include <RigTheMap/Player/PlayerController.hpp>
#include <cmath>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::PlayerController
template<> void Canis::EditorExports<RigTheMap::PlayerController>::Register(Canis::ScriptConf& playerControllerConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(playerControllerConfig, RigTheMap::PlayerController, mouseSensitivity);
    REGISTER_PROPERTY(playerControllerConfig, RigTheMap::PlayerController, stickSpeed);
    REGISTER_PROPERTY(playerControllerConfig, RigTheMap::PlayerController, pitchLimit);
}
// CANIS EDITOR EXPORTS END RigTheMap::PlayerController
namespace RigTheMap
{
namespace
{
ScriptConf playerControllerConfig;
}

void PlayerController::Update(float _deltaTime)
{
    (void)_deltaTime;
    auto &input = entity.scene.GetInputManager();
    const bool trigger = input.Action(InputAction::FireTrigger).value.x > .5f;
    const auto fire = input.Action(InputAction::Fire);
    m_input.move = input.Action(InputAction::Move).value;
    m_input.mouse = input.Action(InputAction::LookDelta).value;
    m_input.stick = input.Action(InputAction::AimStick).value;
    m_input.fire = trigger || fire.down;
    m_input.place = (trigger && !m_triggerDown) || fire.pressed;
    m_triggerDown = trigger;
    m_input.jump = input.Action(InputAction::Jump).down;
    m_input.sprint = input.Action(InputAction::Sprint).down;
    m_input.reload = input.Action(InputAction::Reload).pressed;
    m_input.primary = input.Action(InputAction::EquipPrimary).pressed;
    m_input.secondary = input.Action(InputAction::EquipSecondary).pressed;
    m_input.selection = (input.VerticalScroll() < 0 || input.Action(InputAction::NextPiece).pressed) -
                        (input.VerticalScroll() > 0 || input.Action(InputAction::PreviousPiece).pressed);
    const float rotation = input.Action(InputAction::RotatePiece).value.x;
    m_input.rotation = (rotation > .5f) - (rotation < -.5f);
}

Vector2 PlayerController::ApplyLook(Vector2 _look, float _deltaTime) const
{
    _look.x = Remainder(
        _look.x + m_input.mouse.x * mouseSensitivity + m_input.stick.x * stickSpeed * _deltaTime, TAU);
    const float limit = Clamp(pitchLimit, 0.f, 1.5f);
    _look.y =
        Clamp(_look.y - m_input.mouse.y * mouseSensitivity + m_input.stick.y * stickSpeed * _deltaTime,
                     -limit, limit);
    return _look;
}

void PlayerController::SetFixedStep(std::function<void(float)> _step)
{
    m_step = std::move(_step);
}

void PlayerController::FixedUpdate(float _deltaTime)
{
    if (m_step)
        m_step(_deltaTime);
}

void RegisterPlayerControllerScript(App &_app)
{
    Canis::EditorExports<RigTheMap::PlayerController>::Register(playerControllerConfig);
    DEFAULT_CONFIG(playerControllerConfig, PlayerController);
    playerControllerConfig.DEFAULT_DRAW_INSPECTOR(PlayerController);
    _app.RegisterScript(playerControllerConfig);
}

DEFAULT_UNREGISTER_SCRIPT(playerControllerConfig, PlayerController)
} // namespace RigTheMap
