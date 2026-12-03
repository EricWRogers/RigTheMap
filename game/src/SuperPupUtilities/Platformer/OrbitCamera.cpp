#include <SuperPupUtilities/Platformer/OrbitCamera.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <InputActions.generated.hpp>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;
    void OrbitCamera::Ready()
    {
        if (auto* transform = target.TryGetComponent<Transform>())
            m_focus = transform->GetGlobalPosition() + Vector3(0, 0.6f, 0);

        Update(0.0f);
    }

    void OrbitCamera::Update(float _dt)
    {
        auto* targetTransform = target.TryGetComponent<Transform>();
        auto* transform = entity.TryGetComponent<Transform>();

        if (!targetTransform || !transform)
            return;

        auto& input = entity.scene.GetInputManager();
        const auto orbit = input.Action(InputAction::Orbit).value;

        yaw -= orbit.x * rotationSpeed * _dt;
        pitch = Clamp(pitch + orbit.y * rotationSpeed * _dt, 0.174533f, 1.396263f);
        distance = Clamp(distance + input.Action(InputAction::Zoom).value.x * 8.0f * _dt,
                         minimumDistance, maximumDistance);

        const Vector3 targetFocus = targetTransform->GetGlobalPosition() + Vector3(0, 0.6f, 0);
        Lerp(m_focus, m_focus, targetFocus, 1.0f - Exp(-followSpeed * _dt));

        const float cosPitch = Cos(pitch);
        const Vector3 offset(Sin(yaw) * cosPitch, Sin(pitch), Cos(yaw) * cosPitch);
        float cameraDistance = distance;

        RaycastHit hit;
        if (entity.scene.Raycast(m_focus, offset, hit, distance, 1u))
            cameraDistance = Max(0.5f, hit.distance - 0.2f);

        transform->position = m_focus + offset * cameraDistance;
        transform->LookAt(m_focus);
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::OrbitCamera
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::OrbitCamera>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, target);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, distance);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, minimumDistance);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, maximumDistance);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, yaw);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, pitch);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, rotationSpeed);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::OrbitCamera, followSpeed);
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::OrbitCamera
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterOrbitCameraScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::OrbitCamera>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::OrbitCamera);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::OrbitCamera);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, OrbitCamera)
}
