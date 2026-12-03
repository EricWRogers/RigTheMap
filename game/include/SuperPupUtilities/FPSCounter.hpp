#pragma once

#include <Canis/Components.hpp>

namespace SuperPupUtilities
{
    class FPSCounter : public Canis::ScriptableEntity
    {
    private:

    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::FPSCounter";

        CANIS_EDITOR_EXPORT float moveForce = 35.0f;
        CANIS_EDITOR_EXPORT float jumpImpulse = 7.5f;
        CANIS_EDITOR_EXPORT float groundCheckDistance = 0.75f;
        CANIS_EDITOR_EXPORT Canis::Mask groundCollisionMask = Canis::Rigidbody::DefaultLayer;
        CANIS_EDITOR_EXPORT float pickupRadius = 1.15f;

        FPSCounter(Canis::Entity &_entity) : Canis::ScriptableEntity(_entity) {}

        void Create();
        void Ready();
        void Destroy();
        void Update(float _dt);
    };

    extern void RegisterFPSCounterScript(Canis::App& _app);
    extern void UnRegisterFPSCounterScript(Canis::App& _app);
}
