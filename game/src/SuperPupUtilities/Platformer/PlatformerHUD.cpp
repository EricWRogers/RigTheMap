#include <SuperPupUtilities/Platformer/PlatformerHUD.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <SuperPupUtilities/Managers/WalletManager.hpp>
#include <SuperPupUtilities/Managers/ScoreManager.hpp>
#include <string>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;
    using namespace SuperPupUtilities::Managers;

    void PlatformerHUD::Ready()
    {
        auto* wallet = managerEntity.GetScript<WalletManager>();
        if (!wallet)
            wallet = WalletManager::instance;

        if (wallet)
            OnCoinsChanged(CoinInfo{0, wallet->GetCoin()});

        auto* score = managerEntity.GetScript<ScoreManager>();
        if (!score)
            score = ScoreManager::instance;

        if (score)
            OnScoreChanged(ScoreInfo{score->GetScore(), 0, Vector3(0)});
    }

    void PlatformerHUD::OnCoinsChanged(const CoinInfo& _info)
    {
        if (auto* text = coinText.TryGetComponent<Text>())
            text->SetText("COINS  " + std::to_string(_info.coin) + " / " + std::to_string(totalCoins));

        auto* message = messageText.TryGetComponent<Text>();
        if (!message)
            return;

        if (_info.coin >= totalCoins)
            message->SetText("ALL COINS FOUND!   R / START TO PLAY AGAIN");
        else
            message->SetText("EXPLORE THE ISLANDS. COLLECT ALL " + std::to_string(totalCoins) + " COINS.");
    }

    void PlatformerHUD::OnScoreChanged(const ScoreInfo& _info)
    {
        if (auto* text = scoreText.TryGetComponent<Text>())
            text->SetText("SCORE  " + std::to_string(_info.score));
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::PlatformerHUD
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::PlatformerHUD>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD, managerEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD, coinText);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD, scoreText);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD, messageText);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD, totalCoins);
    RegisterSignalAction(scriptConf, "OnCoinsChanged", static_cast<void(SuperPupUtilities::Platformer::PlatformerHUD::*)(const SuperPupUtilities::Managers::CoinInfo&)>(&SuperPupUtilities::Platformer::PlatformerHUD::OnCoinsChanged));
    RegisterSignalAction(scriptConf, "OnScoreChanged", static_cast<void(SuperPupUtilities::Platformer::PlatformerHUD::*)(const SuperPupUtilities::Managers::ScoreInfo&)>(&SuperPupUtilities::Platformer::PlatformerHUD::OnScoreChanged));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::PlatformerHUD
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterPlatformerHUDScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::PlatformerHUD>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::PlatformerHUD);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::PlatformerHUD);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, PlatformerHUD)
}
