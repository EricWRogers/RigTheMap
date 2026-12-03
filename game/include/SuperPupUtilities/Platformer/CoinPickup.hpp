#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Components.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class CoinPickup : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::CoinPickup";
        CANIS_EDITOR_EXPORT Canis::Entity playerEntity = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity managerEntity = nullptr;
        CANIS_EDITOR_EXPORT int value = 1;
        CANIS_EDITOR_EXPORT int points = 100;
        CANIS_EDITOR_EXPORT float pickupRadius = 0.65f;
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle pickupSound;
        CANIS_EDITOR_EXPORT Canis::SceneAssetHandle pickupEffectPrefab;

        explicit CoinPickup(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Ready() override;
        void Update(float _dt) override;
        CANIS_EDITOR_EXPORT void Collect();
        bool IsCollected() const { return m_collected; }

    private:
        float m_baseHeight = 0.0f;
        float m_time = 0.0f;
        bool m_collected = false;

    };

    void RegisterCoinPickupScript(Canis::App& _app);
    void UnRegisterCoinPickupScript(Canis::App& _app);
}
