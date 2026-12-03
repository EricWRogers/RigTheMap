#include <SuperPupUtilities/Helper/Timer.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Math.hpp>
#include <utility>

using namespace Canis;

namespace SuperPupUtilities::Helper
{
    void Timer::Create() {
        if (autoStart)
            Start();
    }

    void Timer::Start() {
        Validate(countDownTime);
        countDownTime = Max(0.f, countDownTime);
        timeLeft = countDownTime;
        active = true;
    }

    void Timer::Start(float _time) {
        countDownTime = _time;
        Start();
    }

    void Timer::Start(float _time, bool _autoRestart) {
        autoRestart = _autoRestart;
        Start(_time);
    }

    void Timer::Start(float _time, bool _autoRestart, Signal<Entity> _signalCallBack) {
        Timeout = std::move(_signalCallBack);
        Start(_time, _autoRestart);
    }

    void Timer::Start(float _time, bool _autoRestart, void (*_callBack)()) {
        Signal<Entity> callback;

        if (_callBack)
            callback.Connect([_callBack](const Entity&) { _callBack(); });

        Start(_time, _autoRestart, std::move(callback));
    }

}

// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Helper::Timer
template<> void Canis::EditorExports<SuperPupUtilities::Helper::Timer>::Register(Canis::ScriptConf& componentConf)
{
    using namespace SuperPupUtilities::Helper;
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, active);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, Timeout);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, physicsClock);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, autoStart);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, autoRestart);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, countDownTime);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, timeScale);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Timer, timeLeft);
    RegisterSignalAction(componentConf, "Start", static_cast<void(SuperPupUtilities::Helper::Timer::*)()>(&SuperPupUtilities::Helper::Timer::Start));
    RegisterSignalAction(componentConf, "Start (time)", static_cast<void(SuperPupUtilities::Helper::Timer::*)(float)>(&SuperPupUtilities::Helper::Timer::Start));
    RegisterSignalAction(componentConf, "Start (time, autoRestart)", static_cast<void(SuperPupUtilities::Helper::Timer::*)(float, bool)>(&SuperPupUtilities::Helper::Timer::Start), {"time", "autoRestart"});
    RegisterSignalAction(componentConf, "Start (time, autoRestart, callback)", static_cast<void(SuperPupUtilities::Helper::Timer::*)(float, bool, Canis::Signal<Canis::Entity>)>(&SuperPupUtilities::Helper::Timer::Start), {"time", "autoRestart", "callback"});
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Helper::Timer
namespace SuperPupUtilities::Helper
{
    namespace
    {
        Canis::ComponentConf componentConf = {};
    }

    void RegisterTimerComponent(Canis::App& _app)
    {
        // The static_cast<void(Time::*)()>(&) is because Start is overloaded

        Canis::EditorExports<SuperPupUtilities::Helper::Timer>::Register(componentConf);
        DEFAULT_COMPONENT_CONFIG(componentConf, SuperPupUtilities::Helper::Timer);

        componentConf.DEFAULT_DRAW_COMPONENT_INSPECTOR(SuperPupUtilities::Helper::Timer);

        _app.RegisterComponent(componentConf);
    }

    DEFAULT_UNREGISTER_COMPONENT(componentConf, Timer)

}
