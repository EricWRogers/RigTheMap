#pragma once

#include <Canis/Components.hpp>
#include <SuperPupUtilities/Managers/WalletManager.hpp>
#include <SuperPupUtilities/Managers/ScoreManager.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class PlatformerHUD : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::PlatformerHUD";
        CANIS_EDITOR_EXPORT Canis::Entity managerEntity = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity coinText = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity scoreText = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity messageText = nullptr;
        CANIS_EDITOR_EXPORT int totalCoins = 14;

        explicit PlatformerHUD(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        void Ready() override;
        CANIS_EDITOR_EXPORT void OnCoinsChanged(const SuperPupUtilities::Managers::CoinInfo& _info);
        CANIS_EDITOR_EXPORT void OnScoreChanged(const SuperPupUtilities::Managers::ScoreInfo& _info);


    };

    void RegisterPlatformerHUDScript(Canis::App& _app);
    void UnRegisterPlatformerHUDScript(Canis::App& _app);
}
