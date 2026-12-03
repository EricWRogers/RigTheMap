#include <SuperPupUtilities/Managers/TimerManager.hpp>
#include <SuperPupUtilities/Helper/Timer.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Scene.hpp>
#include <limits>

namespace SuperPupUtilities::Managers
{
    void TimerManager::Create() {}

    void TimerManager::Ready() {}

    static void AdvanceTimers(entt::registry& _registry, float _deltaTime, bool physicsClock) {
        auto view = _registry.view<Helper::Timer>();

        for (const entt::entity handle : view) {
            Helper::Timer& timer = view.get<Helper::Timer>(handle);

            if (timer.physicsClock != physicsClock || !timer.active || timer.entity == nullptr || !timer.entity->Active())
                continue;

            if (timer.timeLeft > 0.0f) {
                timer.timeLeft -= _deltaTime * timer.timeScale;

                // 0.4 seconds is exactly 24 physics ticks. Ignore float roundoff at zero.
                const float tolerance = physicsClock ? std::numeric_limits<float>::epsilon() * timer.countDownTime : 0.0f;
                if (timer.timeLeft <= tolerance) {
                    timer.timeLeft = 0.0f;

                    // Schedule a repeat before emitting. A callback can then
                    // restart, reconfigure or remove the timer safely.
                    if (timer.autoRestart)
                        timer.Start();
                    timer.Timeout.Emit(*timer.entity);
                }
            }
        }
    }

    void TimerManager::Update(entt::registry& registry, float dt)
    {
        AdvanceTimers(registry, dt, false);
    }

    bool TimerManager::UsesFixedUpdate() const
    {
        if (!scene) return false;
        auto timers = scene->GetRegistry().view<Helper::Timer>();
        for (auto handle : timers)
            if (timers.get<Helper::Timer>(handle).physicsClock) return true;
        return false;
    }

    void TimerManager::FixedUpdate(entt::registry& registry, float dt)
    {
        AdvanceTimers(registry, dt, true);
    }

    void TimerManager::OnDestroy() {}

    namespace
    {
        Canis::SystemConf systemConf = {};
    }

    void RegisterTimerManagerSystem(Canis::App& _app)
    {
        DEFAULT_SYSTEM_CONFIG(systemConf, SuperPupUtilities::Managers::TimerManager, Canis::SystemPipeline::Update);
        _app.RegisterSystem(systemConf);
    }

    DEFAULT_UNREGISTER_SYSTEM(systemConf, TimerManager)

}
