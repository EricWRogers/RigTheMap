#include <SuperPupUtilities/Helper/Health.hpp>
#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Math.hpp>
#include <cmath>


using namespace Canis;

namespace SuperPupUtilities::Helper
{
    void Health::NormalizeHealth()
    {
        Validate(maxHealth);
        Validate(currentHealth);

        maxHealth = Max(0.0f, maxHealth);

        currentHealth = Min(Max(currentHealth, 0.0f), maxHealth);
    }

    void Health::Damage(float _amount)
    {
        NormalizeHealth();
        if (!IsAlive() || !std::isfinite(_amount) || _amount <= 0.0f) return;

        _amount = Min(_amount, currentHealth);
        currentHealth -= _amount;

        const HealthChangedObject change{maxHealth, currentHealth, -_amount};

        Entity owner(entity);

        if (currentHealth <= 0.0f)
            outOfHealth.Emit();
        else
            hurt.Emit();

        if (auto* health = owner.TryGetComponent<Health>())
            health->healthChanged.Emit(change);
    }

    void Health::Heal(float _amount)
    {
        NormalizeHealth();

        if (!IsAlive() || _amount <= 0.0f) return;

        currentHealth = Min(currentHealth + _amount, maxHealth);

        const HealthChangedObject change{maxHealth, currentHealth, _amount};

        Entity owner(entity);

        healed.Emit(_amount);

        if (auto* health = owner.TryGetComponent<Health>())
            health->healthChanged.Emit(change);
    }

    void Health::MaxHeal()
    {
        if (!IsAlive()) return;

        Heal(maxHealth - currentHealth);
    }

    void Health::Revive(float _amount)
    {
        NormalizeHealth();

        if (IsAlive() || _amount <= 0.0f) return;

        _amount = Min(_amount, maxHealth);

        if (_amount <= 0.0f) return;

        currentHealth = _amount;

        const HealthChangedObject change{maxHealth, currentHealth, _amount};

        Entity owner(entity);

        healed.Emit(_amount);

        if (auto* health = owner.TryGetComponent<Health>())
            health->healthChanged.Emit(change);
    }

    void Health::Kill()
    {
        Damage(currentHealth);
    }

    void Health::DestroyEntity() {
        if (entity) entity->Destroy();
    }

    void Health::MaxRevie() {
        Revive(maxHealth);
    }
}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Helper::Health
template<> void Canis::EditorExports<SuperPupUtilities::Helper::Health>::Register(Canis::ScriptConf& componentConf)
{
    using namespace SuperPupUtilities::Helper;
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, maxHealth);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, currentHealth);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, healthChanged);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, healed);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, hurt);
    REGISTER_PROPERTY(componentConf, SuperPupUtilities::Helper::Health, outOfHealth);
    RegisterSignalAction(componentConf, "Damage", static_cast<void(SuperPupUtilities::Helper::Health::*)(float)>(&SuperPupUtilities::Helper::Health::Damage));
    RegisterSignalAction(componentConf, "Heal", static_cast<void(SuperPupUtilities::Helper::Health::*)(float)>(&SuperPupUtilities::Helper::Health::Heal));
    RegisterSignalAction(componentConf, "Heal to Maximum", static_cast<void(SuperPupUtilities::Helper::Health::*)()>(&SuperPupUtilities::Helper::Health::MaxHeal));
    RegisterSignalAction(componentConf, "Revive", static_cast<void(SuperPupUtilities::Helper::Health::*)(float)>(&SuperPupUtilities::Helper::Health::Revive));
    RegisterSignalAction(componentConf, "Revive to Maximum", static_cast<void(SuperPupUtilities::Helper::Health::*)()>(&SuperPupUtilities::Helper::Health::MaxRevie));
    RegisterSignalAction(componentConf, "Kill", static_cast<void(SuperPupUtilities::Helper::Health::*)()>(&SuperPupUtilities::Helper::Health::Kill));
    RegisterSignalAction(componentConf, "Destroy Entity", static_cast<void(SuperPupUtilities::Helper::Health::*)()>(&SuperPupUtilities::Helper::Health::DestroyEntity));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Helper::Health
namespace SuperPupUtilities::Helper
{
    namespace { ComponentConf componentConf; }

    void RegisterHealthComponent(App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Helper::Health>::Register(componentConf);
        DEFAULT_COMPONENT_CONFIG(componentConf, SuperPupUtilities::Helper::Health);
        componentConf.DEFAULT_DRAW_COMPONENT_INSPECTOR(SuperPupUtilities::Helper::Health);
        _app.RegisterComponent(componentConf);
    }

    DEFAULT_UNREGISTER_COMPONENT(componentConf, Health)
}
