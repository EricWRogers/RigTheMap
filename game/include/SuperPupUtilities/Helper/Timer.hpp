#pragma once

#include <Canis/Components.hpp>
#include <Canis/Signal.hpp>

namespace Canis
{
    class App;
}

namespace SuperPupUtilities::Helper
{
    struct Timer
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Helper::Timer";

        Timer() = default;
        explicit Timer(Canis::Entity& _entity) : entity(&_entity) {}

        void Create();
        // Start resets the countdown. Overloads without a callback keep Timeout.
        CANIS_EDITOR_EXPORT void Start();
        CANIS_EDITOR_EXPORT void Start(float _time);
        CANIS_EDITOR_EXPORT void Start(float _time, bool _autoRestart);
        // Callback overloads replace Timeout; signal listeners can be saved in scenes.
        CANIS_EDITOR_EXPORT void Start(float _time, bool _autoRestart, Canis::Signal<Canis::Entity> _signalCallBack);
        // Native-only function pointers are not serialized or exported.
        void Start(float _time, bool _autoRestart, void (*_callBack)());

        Canis::Entity* entity = nullptr;
        CANIS_EDITOR_EXPORT bool active = true;

        CANIS_EDITOR_EXPORT Canis::Signal<Canis::Entity> Timeout;

        // Physics-clock timers advance before fixed gameplay callbacks.
        CANIS_EDITOR_EXPORT bool physicsClock = false;
        CANIS_EDITOR_EXPORT bool autoStart = false;
        CANIS_EDITOR_EXPORT bool autoRestart = false;

        CANIS_EDITOR_EXPORT float countDownTime = 1.0f;
        CANIS_EDITOR_EXPORT float timeScale = 1.0f;
        CANIS_EDITOR_EXPORT float timeLeft = 0.0f;
    };


    void RegisterTimerComponent(Canis::App& _app);
    void UnRegisterTimerComponent(Canis::App& _app);
}
