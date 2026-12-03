#include <SuperPupUtilities/Platformer/PlatformerPlayer.hpp>

#include <Canis/App.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/InputManager.hpp>
#include <Canis/Math.hpp>
#include <Canis/VFX/Particles.hpp>
#include <InputActions.generated.hpp>
#include <SuperPupUtilities/Platformer/BreakableBrick.hpp>
#include <SuperPupUtilities/Platformer/FallingPlatform.hpp>
#include <SuperPupUtilities/Platformer/OrbitCamera.hpp>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;

    void PlatformerPlayer::Restart()
    {
        entity.scene.app->LoadScene(restartScene);
    }

    void PlatformerPlayer::Destroy()
    {
        if (m_footstepChannel >= 0)
            AudioManager::StopSound(m_footstepChannel);
    }

    void PlatformerPlayer::Update(float _dt)
    {
        auto* transform = entity.TryGetComponent<Transform>();
        auto* body = entity.TryGetComponent<Rigidbody>();

        if (!transform || !body)
            return;

        auto& input = entity.scene.GetInputManager();
        if (transform->position.y < fallHeight || input.Action(InputAction::Restart).pressed)
        {
            Restart();
            return;
        }

        // Rendering can run several times between fixed physics steps. Preserve
        // the last command (especially a jump) until Jolt consumes it.
        Vector3 velocity = body->hasPendingLinearVelocity
            ? body->pendingLinearVelocity : body->linearVelocity;

        RaycastHit ground;
        const bool grounded = velocity.y <= 0.1f && entity.scene.Raycast(
            transform->position + Vector3(0, 0.3f, 0), Vector3(0, -1, 0), ground, 0.38f, 1u)
            && ground.normal.y > 0.55f;

        auto* visual = visualEntity.TryGetComponent<Transform>();
        if (grounded)
        {
            m_jumpsUsed = 0;

            if (!m_grounded && m_previousFallSpeed < -2.0f)
            {
                AudioManager::PlaySFX(landSound, 0.35f);

                if (visual)
                    visual->scale = Vector3(1.25f, 0.75f, 1.25f);
            }

            if (auto* platform = ground.entity.GetScript<FallingPlatform>())
                platform->Trigger();
        }
        else if (m_grounded && m_jumpsUsed == 0)
        {
            m_jumpsUsed = 1;
        }

        m_grounded = grounded;

        Vector2 move = input.Action(InputAction::Move).value;
        const float moveLengthSquared = Dot(move, move);
        if (moveLengthSquared > 1.0f)
            move = Normalize(move);

        float yaw = 0.0f;
        if (auto* camera = cameraEntity.GetScript<OrbitCamera>())
            yaw = camera->GetYaw();

        const Vector3 direction = glm::angleAxis(yaw, Vector3(0, 1, 0)) * Vector3(move.x, 0, -move.y);
        const float blend = 1.0f - Exp(-acceleration * _dt);

        if (moveLengthSquared <= 0.000001f)
        {
            // Stop horizontal drift on frictionless terrain while preserving vertical velocity.
            velocity.x = 0.0f;
            velocity.z = 0.0f;
        }
        else
        {
            velocity.x = Lerp(velocity.x, direction.x * movementSpeed, blend);
            velocity.z = Lerp(velocity.z, direction.z * movementSpeed, blend);
        }

        if (input.Action(InputAction::Jump).pressed && m_jumpsUsed < 2)
        {
            ++m_jumpsUsed;
            velocity.y = jumpStrength;
            m_grounded = false;
            AudioManager::PlaySFX(jumpSound, 0.35f);

            if (visual)
                visual->scale = Vector3(0.65f, 1.4f, 0.65f);
        }

        if (velocity.y > 0.0f)
        {
            RaycastHit ceiling;
            if (entity.scene.Raycast(transform->position + Vector3(0, 0.7f, 0), Vector3(0, 1, 0),
                                     ceiling, 0.4f + velocity.y * _dt, 1u))
            {
                if (auto* brick = ceiling.entity.GetScript<BreakableBrick>())
                    brick->Break();
            }
        }

        body->SetLinearVelocity(velocity);
        m_previousFallSpeed = velocity.y;

        const float speed = glm::length(Vector2(velocity.x, velocity.z));
        if (visual)
        {
            Lerp(visual->scale, visual->scale, Vector3(1), blend);

            if (speed > 0.1f)
            {
                const float heading = Atan2(velocity.x, velocity.z);
                const Quaternion headingRotation = glm::angleAxis(heading, Vector3(0, 1, 0));
                visual->rotation = glm::slerp(visual->rotation, headingRotation, blend);
            }
        }

        if (auto* animation = visualEntity.TryGetComponent<ModelAnimation>())
        {
            constexpr int idleClip = 1;
            constexpr int runClip = 2;
            constexpr int airborneClip = 3;

            int clip = idleClip;
            if (!m_grounded)
                clip = airborneClip;
            else if (speed > 0.2f)
                clip = runClip;

            if (animation->animationIndex != clip)
                animation->animationTime = 0;

            animation->animationIndex = clip;
            animation->animationSpeed = clip == runClip ? speed / movementSpeed : 1.0f;
        }

        if (auto* dust = entity.TryGetComponent<ParticleEmitter>())
        {
            if (!dust->initialized)
                dust->Play();

            dust->playing = m_grounded && speed > movementSpeed * 0.75f;
        }

        if (m_grounded && speed > 0.5f)
        {
            if (m_footstepChannel < 0)
                m_footstepChannel = AudioManager::PlaySFX(footstepSound, 0.15f, true);
        }
        else if (m_footstepChannel >= 0)
        {
            AudioManager::StopSound(m_footstepChannel);
            m_footstepChannel = -1;
        }
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::PlatformerPlayer
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::PlatformerPlayer>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, cameraEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, visualEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, movementSpeed);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, jumpStrength);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, acceleration);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, fallHeight);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, restartScene);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, jumpSound);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, landSound);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer, footstepSound);
    RegisterSignalAction(scriptConf, "Restart", static_cast<void(SuperPupUtilities::Platformer::PlatformerPlayer::*)()>(&SuperPupUtilities::Platformer::PlatformerPlayer::Restart));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::PlatformerPlayer
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterPlatformerPlayerScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::PlatformerPlayer>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::PlatformerPlayer);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::PlatformerPlayer);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, PlatformerPlayer)
}
