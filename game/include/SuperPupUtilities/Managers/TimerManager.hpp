#pragma once

#include <Canis/System.hpp>

namespace Canis
{
    class App;
}

namespace SuperPupUtilities::Managers
{
    class TimerManager : public Canis::System
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Managers::TimerManager";

        TimerManager() : Canis::System() { m_name = type_name<TimerManager>(); }

        void Create() override;
        void Ready() override;
        void Update(entt::registry &_registry, float _deltaTime) override;
        bool UsesFixedUpdate() const override;
        void FixedUpdate(entt::registry& registry, float dt) override;
        void OnDestroy() override;
    };

    void RegisterTimerManagerSystem(Canis::App& _app);
    void UnRegisterTimerManagerSystem(Canis::App& _app);
}
