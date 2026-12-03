#include <SuperPupUtilities/Platformer/FallingPlatform.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <SuperPupUtilities/Helper/Timer.hpp>
#include <Canis/AudioManager.hpp>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;
    using namespace SuperPupUtilities::Helper;

    void FallingPlatform::Ready()
    {
        auto* timer = entity.TryGetComponent<Timer>();

        if (!timer)
            timer = entity.AddComponent<Timer>();

        timer->Timeout.Connect(
            [self = ScriptHandle<FallingPlatform>(this)](const Entity&) {
                if (auto* platform = self.TryGet())
                    platform->BeginFall();
            }
        );
    }

    void FallingPlatform::Trigger()
    {
        if (m_triggered)
            return;

        m_triggered = true;

        AudioManager::PlaySFX(fallSound, 0.35f);

        if (auto* timer = entity.TryGetComponent<Timer>())
            timer->Start(fallDelay, false);
    }

    void FallingPlatform::BeginFall() {
        m_falling = true;
    }

    void FallingPlatform::Update(float _dt)
    {
        if (!m_falling)
            return;

        auto* body = entity.TryGetComponent<Rigidbody>();
        auto* transform = entity.TryGetComponent<Transform>();

        if (!body || !transform)
            return;

        m_velocity += gravity * _dt;

        body->Move(Vector3(0, -m_velocity * _dt, 0));

        if (transform->position.y < -10.0f)
            entity.Destroy();
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::FallingPlatform
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::FallingPlatform>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::FallingPlatform, fallDelay);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::FallingPlatform, gravity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::FallingPlatform, fallSound);
    RegisterSignalAction(scriptConf, "Trigger", static_cast<void(SuperPupUtilities::Platformer::FallingPlatform::*)()>(&SuperPupUtilities::Platformer::FallingPlatform::Trigger));
    RegisterSignalAction(scriptConf, "BeginFall", static_cast<void(SuperPupUtilities::Platformer::FallingPlatform::*)()>(&SuperPupUtilities::Platformer::FallingPlatform::BeginFall));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::FallingPlatform
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterFallingPlatformScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::FallingPlatform>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::FallingPlatform);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::FallingPlatform);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, FallingPlatform)
}
