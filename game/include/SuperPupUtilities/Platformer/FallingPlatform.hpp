#pragma once

#include <Canis/Components.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class FallingPlatform : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::FallingPlatform";
        CANIS_EDITOR_EXPORT float fallDelay = 0.15f;
        CANIS_EDITOR_EXPORT float gravity = 15.0f;

        explicit FallingPlatform(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Ready() override;
        void Update(float _dt) override;
        CANIS_EDITOR_EXPORT void Trigger();
        CANIS_EDITOR_EXPORT void BeginFall();
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle fallSound;
        bool IsFalling() const { return m_falling; }

    private:
        bool m_triggered = false;
        bool m_falling = false;
        float m_velocity = 0.0f;

    };

    void RegisterFallingPlatformScript(Canis::App& _app);
    void UnRegisterFallingPlatformScript(Canis::App& _app);
}
