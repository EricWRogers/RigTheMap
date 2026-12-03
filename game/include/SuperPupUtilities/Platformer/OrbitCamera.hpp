#pragma once

#include <Canis/Components.hpp>
#include <Canis/Math.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class OrbitCamera : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::OrbitCamera";
        CANIS_EDITOR_EXPORT Canis::Entity target = nullptr;
        CANIS_EDITOR_EXPORT float distance = 10.0f;
        CANIS_EDITOR_EXPORT float minimumDistance = 4.0f;
        CANIS_EDITOR_EXPORT float maximumDistance = 16.0f;
        CANIS_EDITOR_EXPORT float yaw = -0.785398f;
        CANIS_EDITOR_EXPORT float pitch = 0.436332f;
        CANIS_EDITOR_EXPORT float rotationSpeed = 2.1f;
        CANIS_EDITOR_EXPORT float followSpeed = 6.0f;

        explicit OrbitCamera(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Ready() override;
        void Update(float _dt) override;
        float GetYaw() const { return yaw; }

    private:
        Canis::Vector3 m_focus = Canis::Vector3(0.0f);

    };

    void RegisterOrbitCameraScript(Canis::App& _app);
    void UnRegisterOrbitCameraScript(Canis::App& _app);
}
