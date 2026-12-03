#pragma once

#include <Canis/Components.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class FloatingCloud : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::FloatingCloud";
        CANIS_EDITOR_EXPORT float amplitude = 0.35f;
        CANIS_EDITOR_EXPORT float frequency = 0.7f;

        explicit FloatingCloud(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Ready() override;
        void Update(float _dt) override;

    private:
        float m_height = 0.0f;
        float m_time = 0.0f;

    };

    void RegisterFloatingCloudScript(Canis::App& _app);
    void UnRegisterFloatingCloudScript(Canis::App& _app);
}
