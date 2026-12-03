#include <SuperPupUtilities/Platformer/CoinPickup.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Scene.hpp>
#include <SuperPupUtilities/Managers/WalletManager.hpp>
#include <SuperPupUtilities/Managers/ScoreManager.hpp>
#include <Canis/AudioManager.hpp>
#include <cmath>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;
    using namespace SuperPupUtilities::Managers;

    void CoinPickup::Ready()
    {
        if (auto* transform = entity.TryGetComponent<Transform>())
            m_baseHeight = transform->position.y;
    }

    void CoinPickup::Collect()
    {
        if (m_collected)
            return;

        m_collected = true;

        const auto position = entity.GetComponent<Transform>().GetGlobalPosition();

        entity.GetComponent<Transform>().active = false;

        AudioManager::PlaySFX(pickupSound, 0.4f);

        if (!pickupEffectPrefab.Empty())
        {
            auto root = entity.scene.Instantiate(pickupEffectPrefab);

            if (root.size() > 0)
            {
                if (auto* transform = root[0]->TryGetComponent<Transform>())
                    transform->position += position;
            }
        }
        else
        {
            Debug::Warning("CoinPickup is missing pickupEffectPrefab");
        }

        if (WalletManager::instance)
            WalletManager::instance->Earn(value, position);

        if (ScoreManager::instance)
            ScoreManager::instance->AddPoints(points, position);
    }

    void CoinPickup::Update(float _dt)
    {
        if (m_collected)
            return;

        if (!entity.HasComponent<Transform>() || !playerEntity.HasComponent<Transform>())
            return;

        auto& transform = entity.GetComponent<Transform>();
        auto& player = playerEntity.GetComponent<Transform>();

        m_time += _dt;

        transform.position.y = m_baseHeight + std::sin(m_time * 5.0f) * 0.15f;
        transform.Rotate(Vector3(0, 2.0f * _dt, 0));

        if (glm::distance(transform.GetGlobalPosition(), player.GetGlobalPosition() + Vector3(0, 0.5f, 0)) <= pickupRadius)
            Collect();
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::CoinPickup
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::CoinPickup>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, playerEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, managerEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, value);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, points);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, pickupRadius);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, pickupSound);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::CoinPickup, pickupEffectPrefab);
    RegisterSignalAction(scriptConf, "Collect", static_cast<void(SuperPupUtilities::Platformer::CoinPickup::*)()>(&SuperPupUtilities::Platformer::CoinPickup::Collect));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::CoinPickup
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterCoinPickupScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::CoinPickup>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::CoinPickup);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::CoinPickup);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, CoinPickup)
}
