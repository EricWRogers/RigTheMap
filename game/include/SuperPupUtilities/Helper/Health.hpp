#pragma once

#include <Canis/Entity.hpp>
#include <Canis/Signal.hpp>

namespace SuperPupUtilities::Helper
{
    struct HealthChangedObject
    {
        float maxHealth;
        float currentHealth;
        float delta;
    };

    struct Health
    {
        static constexpr const char* ScriptName = "SuperPupUtilities::Helper::Health";

        static constexpr bool in_place_delete = true;
        Canis::Entity* entity = nullptr;

        CANIS_EDITOR_EXPORT float maxHealth = 100.0f;
        CANIS_EDITOR_EXPORT float currentHealth = 0.0f;

        CANIS_EDITOR_EXPORT Canis::Signal<HealthChangedObject> healthChanged;
        CANIS_EDITOR_EXPORT Canis::Signal<float> healed;
        CANIS_EDITOR_EXPORT Canis::Signal<> hurt;
        CANIS_EDITOR_EXPORT Canis::Signal<> outOfHealth;

        Health() = default;
        Health(const Health&) = delete;
        Health& operator=(const Health&) = delete;
        Health(Health&&) = delete;
        Health& operator=(Health&&) = delete;
        CANIS_EDITOR_EXPORT void Damage(float _amount);
        CANIS_EDITOR_EXPORT void Heal(float _amount);
        CANIS_EDITOR_EXPORT void MaxHeal();
        CANIS_EDITOR_EXPORT void Revive(float _amount);
        CANIS_EDITOR_EXPORT void MaxRevie();
        CANIS_EDITOR_EXPORT void Kill();
        CANIS_EDITOR_EXPORT void DestroyEntity();
        bool IsAlive() const { return currentHealth > 0.0f; }

    private:
        void NormalizeHealth();
    };

    void RegisterHealthComponent(Canis::App& _app);
    void UnRegisterHealthComponent(Canis::App& _app);
}
