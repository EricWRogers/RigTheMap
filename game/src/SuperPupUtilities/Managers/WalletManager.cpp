#include <SuperPupUtilities/Managers/WalletManager.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

namespace SuperPupUtilities::Managers
{
    WalletManager* WalletManager::instance = nullptr;

    void WalletManager::Create()
    {
        if (instance == nullptr)
            instance = this;
    }

    void WalletManager::Ready() {}

    void WalletManager::Destroy()
    {
        if (instance == this)
            instance = nullptr;
    }

    void WalletManager::Update(float _dt) {}

    bool WalletManager::ICanAfford(int _amount) const
    {
        return m_coin >= _amount;
    }

    bool WalletManager::Pay(int _amount)
    {
        if (!ICanAfford(_amount))
            return false;

        m_coin -= _amount;
        Canis::ScriptHandle<WalletManager> self(this);
        if (m_coin <= 0)
            outOfCashEvent.Emit();

        if (auto* wallet = self.TryGet())
            wallet->purchaseEvent.Emit();

        if (auto* wallet = self.TryGet())
            wallet->coinUpdatedEvent.Emit(CoinInfo{-_amount, wallet->m_coin});

        return true;
    }

    void WalletManager::Earn(int _amount)
    {
        Earn(_amount, glm::vec3(0.0f));
    }

    void WalletManager::Earn(int _amount, glm::vec3 _location)
    {
        // The source API accepts a location but does not use it in its events.
        if (m_coin < 0)
            return;

        m_coin += _amount;
        Canis::ScriptHandle<WalletManager> self(this);
        earnEvent.Emit(_amount);

        if (auto* wallet = self.TryGet())
            wallet->coinUpdatedEvent.Emit(CoinInfo{_amount, wallet->m_coin});
    }
}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Managers::WalletManager
template<> void Canis::EditorExports<SuperPupUtilities::Managers::WalletManager>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Managers;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::WalletManager, coinUpdatedEvent);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::WalletManager, earnEvent);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::WalletManager, purchaseEvent);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::WalletManager, outOfCashEvent);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::WalletManager, m_coin);
    RegisterSignalAction(scriptConf, "Earn (amount)", static_cast<void(SuperPupUtilities::Managers::WalletManager::*)(int)>(&SuperPupUtilities::Managers::WalletManager::Earn));
    RegisterSignalAction(scriptConf, "Earn (amount, location)", static_cast<void(SuperPupUtilities::Managers::WalletManager::*)(int, glm::vec3)>(&SuperPupUtilities::Managers::WalletManager::Earn), {"amount", "location"});
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Managers::WalletManager
namespace SuperPupUtilities::Managers
{
    namespace
    {
        Canis::ScriptConf scriptConf = {};
    }

    void RegisterWalletManagerScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Managers::WalletManager>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Managers::WalletManager);

        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Managers::WalletManager);

        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, WalletManager)
}
