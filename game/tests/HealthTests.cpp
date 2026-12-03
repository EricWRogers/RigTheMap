#include <SuperPupUtilities/Helper/Health.hpp>
#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace Canis;
using namespace SuperPupUtilities::Helper;
static void Check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
static bool Near(float a, float b) { return std::fabs(a - b) < .0001f; }
static SignalListener Action(Entity target, const char* method)
{
    SignalListener listener; listener.target = target; listener.script = Health::ScriptName; listener.method = method; return listener;
}
static Health* Add(Entity owner, float current = 0)
{
    auto* health = owner.AddComponent<Health>(); health->currentHealth = current; return health;
}
static void ComponentAndOperations()
{
    App app; app.scene.app = &app; RegisterHealthComponent(app);
    const auto* conf = app.GetComponentConf(Health::ScriptName);
    Check(conf && conf->kind == RegistryEntryKind::Component && !conf->Construct,
          "Health is still registered as a script");
    auto owner = app.scene.CreateEntity("Health fixture"); auto* health = Add(owner);
    Check(health->entity == owner.TryGet() && owner.GetScripts().empty() && !owner.HasComponent<ScriptComponent>(),
          "Health was not bound to its owner or entered script storage");
    Check(health->currentHealth == 0, "Health silently overwrote authored starting health");
    HealthChangedObject change{}; int changes = 0, hurt = 0, dead = 0; float healedAmount = 0;
    health->healthChanged.Connect([&](const auto& value) { change = value; ++changes; });
    health->hurt.Connect([&] { ++hurt; }); health->outOfHealth.Connect([&] { ++dead; });
    health->healed.Connect([&](float amount) { healedAmount = amount; });
    health->MaxRevie();
    Check(change.maxHealth == 100 && change.currentHealth == 100 && change.delta == 100 && changes == 1,
          "Full revival or its events failed");
    health->Damage(12.75f);
    Check(Near(health->currentHealth, 87.25f) && change.delta == -12.75f && hurt == 1 && dead == 0, "Fractional damage failed");
    health->Heal(1000);
    Check(health->currentHealth == 100 && healedAmount == 1000 && change.delta == 1000,
          "Conversion changed the authored Heal amount/event behavior");
    const auto noops = changes;
    health->MaxHeal(); health->Damage(0); health->Damage(-10); health->Heal(-10); health->Revive(10);
    health->Damage(std::numeric_limits<float>::quiet_NaN());
    Check(changes == noops, "No-op or invalid damage emitted events");
    health->Damage(1000);
    Check(!health->IsAlive() && change.delta == -100 && dead == 1 && hurt == 1, "Lethal damage failed");
    health->Kill(); health->Damage(5); health->MaxHeal(); health->Heal(10);
    Check(dead == 1 && health->currentHealth == 0, "Dead health fired death twice or healed");
    health->Revive(10.5f);
    Check(health->currentHealth == 10.5f && healedAmount == 10.5f && change.delta == 10.5f, "Fractional revival failed");
    Signal<> healing; auto listener = Action(owner, "Heal"); listener.argumentMode = SignalArgumentMode::Constant; listener.constant = 7.25f;
    healing.listeners.push_back(listener);
    Check(healing.IsListenerValid(listener), "Native component signal action is unavailable"); healing.Emit();
    Check(health->currentHealth == 17.75f, "Persistent native Heal action did not run");
    health->Kill(); health->Revive(0); health->Revive(-1);
    Check(!health->IsAlive(), "Non-positive revive amount resurrected Health");
    health->Revive(std::numeric_limits<float>::infinity());
    Check(health->currentHealth == 100, "Revive did not clamp a positive overflow to maximum");
    health->Kill(); health->Revive(500); Check(health->currentHealth == 100, "Revive did not clamp to maximum");
    auto initial = app.scene.CreateEntity("Authored health"); auto* authored = Add(initial, 33.5f);
    app.scene.ForceReady(initial);
    Check(authored->currentHealth == 33.5f && initial.GetScripts().empty(), "Native Health was initialized through script Ready");
    health->Damage(50); health->MaxHeal(); Check(health->currentHealth == 100, "MaxHeal failed");
}
static void SceneAndPrefabBindings()
{
    App app; app.scene.app = &app; RegisterHealthComponent(app);
    auto owner = app.scene.CreateEntity("Sender"), receiver = app.scene.CreateEntity("Receiver");
    auto* health = Add(owner, 40); auto* target = Add(receiver, 20);
    auto listener = Action(receiver, "Heal");
    health->healed.listeners.push_back(listener);
    YAML::Node entities(YAML::NodeType::Sequence);
    entities.push_back(app.scene.EncodeEntity(owner)); entities.push_back(app.scene.EncodeEntity(receiver));
    Check(entities[0][Health::ScriptName]["currentHealth"].as<float>() == 40 &&
          entities[0][Health::ScriptName]["healed"][0]["script"].as<std::string>() == Health::ScriptName,
          "Health identifier or signal serialization changed");
    auto copied = app.scene.LoadEntityNodes(entities, false);
    auto* loaded = copied[0]->TryGetComponent<Health>(); auto* copiedTarget = copied[1]->TryGetComponent<Health>();
    Check(loaded && copiedTarget && loaded->entity == copied[0] && loaded->currentHealth == 40 && copiedTarget->currentHealth == 20,
          "Component values or owner binding did not load");
    Check(loaded->healed.listeners[0].target == copied[1], "Native signal target was not remapped into prefab instance");
    loaded->Heal(5.5f);
    Check(copiedTarget->currentHealth == 25.5f && target->currentHealth == 20,
          "Prefab action invoked the wrong Health instance");
    Check(copied[0]->GetScripts().empty() && copied[1]->GetScripts().empty(), "Prefab created Health script instances");
    // Old scenes use the same YAML component key; the native decoder can read it.
    auto* conf = app.GetComponentConf(Health::ScriptName); conf->Remove(*copied[0]);
    Check(!copied[0]->HasComponent<Health>(), "Inspector removal did not remove native Health");
    conf->Add(*copied[0]); Check(copied[0]->HasComponent<Health>() && copied[0]->GetScripts().empty(), "Inspector Add created a script");
}
static void RemovalDuringSignals()
{
    App app; app.scene.app = &app; RegisterHealthComponent(app);
    auto owner = app.scene.CreateEntity("Replacement lookup"); auto* health = Add(owner, 25);
    int oldChanged = 0, replacementChanged = 0;
    health->healthChanged.Connect([&](const auto&) { ++oldChanged; });
    health->hurt.Connect([&]
    {
        owner.RemoveComponent<Health>(); auto* replacement = Add(owner, 60);
        replacement->healthChanged.Connect([&](const auto&) { ++replacementChanged; });
    });
    health->Damage(5);
    Check(oldChanged == 0 && replacementChanged == 1 && owner.GetComponent<Health>().currentHealth == 60,
          "Follow-up event did not use the current Health component");
    health = &owner.GetComponent<Health>();
    health->outOfHealth.listeners.push_back(Action(owner, "Destroy Entity")); health->Kill();
    Check(!owner, "Native death action could not destroy its owning entity");
    auto healed = app.scene.CreateEntity("Removal during heal"); health = Add(healed, 10);
    health->healed.Connect([&](float) { healed.RemoveComponent<Health>(); }); health->Heal(5);
    Check(!healed.HasComponent<Health>(), "Removing Health while healing failed");
    auto revived = app.scene.CreateEntity("Removal during revive"); health = Add(revived);
    health->healed.Connect([&](float) { revived.RemoveComponent<Health>(); }); health->MaxRevie();
    Check(!revived.HasComponent<Health>(), "Removing Health while reviving failed");
}
int main()
{
    try { ComponentAndOperations(); SceneAndPrefabBindings(); RemovalDuringSignals(); std::cout << "Native Health component checks passed\n"; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
