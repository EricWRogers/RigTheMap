#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Components.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class PlatformerPlayer : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::PlatformerPlayer";
        CANIS_EDITOR_EXPORT Canis::Entity cameraEntity = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity visualEntity = nullptr;
        CANIS_EDITOR_EXPORT float movementSpeed = 4.2f;
        CANIS_EDITOR_EXPORT float jumpStrength = 8.5f;
        CANIS_EDITOR_EXPORT float acceleration = 10.0f;
        CANIS_EDITOR_EXPORT float fallHeight = -10.0f;
        CANIS_EDITOR_EXPORT std::string restartScene = "assets/scenes/superpup-platformer.scene";
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle jumpSound;
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle landSound;
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle footstepSound;

        explicit PlatformerPlayer(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Update(float _dt) override;
        void Destroy() override;
        CANIS_EDITOR_EXPORT void Restart();
        bool IsGrounded() const { return m_grounded; }
        int GetJumpsUsed() const { return m_jumpsUsed; }

    private:
        bool m_grounded = false;
        int m_jumpsUsed = 0;
        int m_footstepChannel = -1;
        float m_previousFallSpeed = 0.0f;

    };

    void RegisterPlatformerPlayerScript(Canis::App& _app);
    void UnRegisterPlatformerPlayerScript(Canis::App& _app);
}
