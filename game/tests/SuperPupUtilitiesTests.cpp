#include <SuperPupUtilities/Inventory.hpp>
#include <SuperPupUtilities/StateMachine.hpp>
#include <SuperPupUtilities/Weapon.hpp>
#include <Canis/Scene.hpp>
#include <Canis/App.hpp>
#include <Canis/Yaml.hpp>
#include <limits>
#include <SuperPupUtilities/Helper/Timer.hpp>
#include <SuperPupUtilities/Managers/TimerManager.hpp>
#include <iostream>
#include <stdexcept>

using namespace Canis;
using namespace SuperPupUtilities;
static void Check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
struct TestState : State
{
    int entered = 0, updated = 0, exited = 0;
    explicit TestState(const char* name) : State(name) {}
    void Enter() override { ++entered; }
    void Update(float) override { ++updated; }
    void Exit() override { ++exited; }
};
static int nativeTimeouts = 0;
static void NativeTimeout() { ++nativeTimeouts; }
static void TimerOverloads()
{
    App app; app.scene.app = &app; Helper::RegisterTimerComponent(app);
    auto owner = app.scene.CreateEntity("Timer");
    auto& timer = *owner.AddComponent<Helper::Timer>();
    Managers::TimerManager manager;
    Check(timer.timeLeft == 0, "Timer started without autoStart");
    int oldCalls = 0;
    timer.Timeout.Connect([&](const Entity&) { ++oldCalls; });
    timer.countDownTime = 2; timer.autoRestart = true; timer.active = false;
    timer.Start();
    Check(timer.active && timer.timeLeft == 2 && timer.autoRestart, "Start did not use existing settings");
    timer.Start(.5f);
    manager.Update(app.scene.GetRegistry(), .5f);
    Check(oldCalls == 1 && timer.timeLeft == .5f && timer.autoRestart, "Start(time) lost repeat settings or listeners");
    timer.Start(.25f, false);
    manager.Update(app.scene.GetRegistry(), .25f);
    Check(oldCalls == 2 && timer.timeLeft == 0 && !timer.autoRestart, "Start(time, repeat) did not set repeat");
    Signal<Entity> callback;
    int calls = 0;
    callback.Connect([&](const Entity& e) { Check(e == owner, "Callback payload was not the timer owner"); ++calls; });
    timer.Start(.1f, false, callback);
    manager.Update(app.scene.GetRegistry(), .1f);
    Check(calls == 1 && oldCalls == 2, "Signal overload did not replace the timeout callback");
    timer.Start(.1f, false, &NativeTimeout);
    manager.Update(app.scene.GetRegistry(), .1f);
    Check(nativeTimeouts == 1 && calls == 1, "Native function callback did not run");
    timer.Start(-1.f, false);
    Check(timer.countDownTime == 0 && timer.timeLeft == 0, "Negative duration was not clamped");
    timer.Start(std::numeric_limits<float>::infinity());
    Check(timer.timeLeft == 0, "Invalid duration was not sanitized");

    const auto* conf = app.GetScriptConf(Helper::Timer::ScriptName);
    Check(conf && conf->signalActions.size() == 4, "Timer did not export exactly the first four overloads");
    Signal<> start;
    SignalListener listener; listener.target = owner; listener.script = Helper::Timer::ScriptName; listener.method = "Start";
    start.listeners.push_back(listener); timer.countDownTime = .75f; start.Emit();
    Check(timer.timeLeft == .75f, "Exported Start did not dispatch");
    start.listeners[0].method = "Start (time)";
    start.listeners[0].argumentMode = SignalArgumentMode::Constant; start.listeners[0].constant = 1.5f;
    start.Emit(); Check(timer.timeLeft == 1.5f, "Exported Start(time) did not dispatch");
    start.listeners[0].method = "Start (time, autoRestart)";
    start.listeners[0].argumentMode = SignalArgumentMode::Configured;
    start.listeners[0].arguments = YAML::Load("{time: 2.5, autoRestart: true}");
    start.Emit(); Check(timer.timeLeft == 2.5f && timer.autoRestart, "Exported Start(time, repeat) did not dispatch");
    auto destination = app.scene.CreateEntity("Callback timer");
    auto& next = *destination.AddComponent<Helper::Timer>(); next.countDownTime = 4;
    Signal<Entity> savedCallback;
    listener.target = destination; savedCallback.listeners.push_back(listener);
    start.listeners[0].method = "Start (time, autoRestart, callback)";
    start.listeners[0].arguments = YAML::Load("{time: 0.25, autoRestart: false}");
    start.listeners[0].arguments["callback"] = EncodeSignal(savedCallback);
    Signal<> loaded;
    Check(DecodeSignal(EncodeSignal(start), app.scene, loaded), "Start callback settings did not deserialize");
    loaded.Emit(); manager.Update(app.scene.GetRegistry(), .25f);
    Check(next.timeLeft > 3 && next.timeLeft <= 4, "Exported callback did not start the destination timer");

    Signal<Entity> restart;
    restart.Connect([&](const Entity&) { timer.Start(3, false); });
    timer.Start(.1f, true, restart); manager.Update(app.scene.GetRegistry(), .1f);
    Check(timer.timeLeft == 3 && !timer.autoRestart, "Automatic repeat overwrote a callback restart");
    Signal<Entity> remove;
    remove.Connect([&](const Entity& value) { auto e = value; e.RemoveComponent<Helper::Timer>(); });
    timer.Start(.1f, true, remove); manager.Update(app.scene.GetRegistry(), .1f);
    Check(!owner.HasComponent<Helper::Timer>(), "Timeout could not remove its timer");
}
int main()
{
    try
    {
        Scene scene; auto owner = scene.CreateEntity("Utility fixture");
        Inventory inventory(owner); inventory.Add("Cell", 3);
        Check(inventory.GetCount("Cell") == 3 && inventory.Remove("Cell", 2) && inventory.GetCount("Cell") == 1,
              "Inventory standalone behavior failed");
        StateMachine machine(owner); TestState idle("Idle"), active("Active");
        machine.AddState(idle); machine.AddState(active);
        Check(machine.ChangeState("Idle"), "State machine did not enter initial state"); machine.Update(.1f);
        Check(machine.ChangeState("Active") && idle.entered == 1 && idle.updated == 1 && idle.exited == 1 && active.entered == 1,
              "State ownership or transitions failed"); machine.ClearStates();
        Check(!idle.GetStateMachine() && !active.GetStateMachine(), "State owner was not cleared");
        Weapon weapon(owner); weapon.Unlock(7);
        Check(weapon.GetAmmo() == 7 && weapon.IsUnlocked(), "Weapon utility requires unrelated game code");
        App timerApp; timerApp.scene.app = &timerApp;
        Helper::RegisterTimerComponent(timerApp);
        auto nodes = YAML::Load("- Entity: 5001\n  Name: Auto-start timer\n  SuperPupUtilities::Helper::Timer: {autoStart: true, countDownTime: 3.25, timeLeft: 0}\n");
        auto loaded = timerApp.scene.LoadEntityNodes(nodes, true);
        Entity timerOwner = loaded.front();
        auto& timer = timerOwner.GetComponent<Helper::Timer>();
        Check(timer.timeLeft == 3.25f, "Timer Create did not apply autoStart after decoding saved countdown");
        int timeouts = 0;
        timer.Timeout.Connect([&](const Entity& value) { Check(value == timerOwner, "Timer signal sent wrong entity"); ++timeouts; });
        Managers::TimerManager timerManager;
        timerManager.Update(timerApp.scene.GetRegistry(), 3.5f);
        timerManager.Update(timerApp.scene.GetRegistry(), 1.f);
        Check(timeouts == 1 && timer.timeLeft == 0, "Timer did not emit its entity payload once at expiry");
        TimerOverloads();
        std::cout << "Standalone SuperPupUtilities checks passed\n";
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
