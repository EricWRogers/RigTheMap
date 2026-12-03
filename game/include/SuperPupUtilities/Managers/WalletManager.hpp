#pragma once

#include <Canis/Components.hpp>
#include <Canis/Signal.hpp>

namespace Canis
{
    class App;
}

namespace SuperPupUtilities::Managers
{
    struct CoinInfo
    {
        int delta;
        int coin;
    };

    class WalletManager : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Managers::WalletManager";
        static WalletManager* instance;

        CANIS_EDITOR_EXPORT Canis::Signal<CoinInfo> coinUpdatedEvent;
        CANIS_EDITOR_EXPORT Canis::Signal<int> earnEvent;
        CANIS_EDITOR_EXPORT Canis::Signal<> purchaseEvent;
        CANIS_EDITOR_EXPORT Canis::Signal<> outOfCashEvent;

        explicit WalletManager(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}

        void Create() override;
        void Ready() override;
        void Destroy() override;
        void Update(float _dt) override;

        int GetCoin() const { return m_coin; }
        bool ICanAfford(int _amount) const;
        bool Pay(int _amount);
        CANIS_EDITOR_EXPORT void Earn(int _amount);
        CANIS_EDITOR_EXPORT void Earn(int _amount, glm::vec3 _location);

    private:
        CANIS_EDITOR_EXPORT int m_coin = 0;
    };

    void RegisterWalletManagerScript(Canis::App& _app);
    void UnRegisterWalletManagerScript(Canis::App& _app);
}
