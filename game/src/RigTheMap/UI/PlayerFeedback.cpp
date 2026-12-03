#include "../PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/PlayerFeedback.hpp>
#include <RigTheMap/Simulation.hpp>
#include <SuperPupUtilities/Helper/Health.hpp>
#include <SuperPupUtilities/Helper/Timer.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::PlayerFeedback
template<> void Canis::EditorExports<RigTheMap::PlayerFeedback>::Register(Canis::ScriptConf& playerFeedbackConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, damageOverlay);
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, sharkOverlay);
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, hurtSound);
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, deathSound);
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, respawnSound);
    REGISTER_PROPERTY(playerFeedbackConfig, RigTheMap::PlayerFeedback, flashSeconds);
    RegisterSignalAction(playerFeedbackConfig, "OnHurt", static_cast<void(RigTheMap::PlayerFeedback::*)()>(&RigTheMap::PlayerFeedback::OnHurt));
    RegisterSignalAction(playerFeedbackConfig, "OnDeath", static_cast<void(RigTheMap::PlayerFeedback::*)()>(&RigTheMap::PlayerFeedback::OnDeath));
}
// CANIS EDITOR EXPORTS END RigTheMap::PlayerFeedback
namespace RigTheMap
{
namespace
{
ScriptConf playerFeedbackConfig;
}

void PlayerFeedback::OnHurt()
{
    if (auto *timer = entity.TryGetComponent<SuperPupUtilities::Helper::Timer>())
        timer->Start(flashSeconds, false);
    PlayCue("damage", hurtSound);
}

void PlayerFeedback::OnDeath()
{
    PlayCue("death", deathSound);
}

void PlayerFeedback::SyncHealth(const Player &_player)
{
    auto &health = entity.GetComponent<SuperPupUtilities::Helper::Health>();
    if (m_observedPlayer != _player.id)
    {
        m_observedPlayer = _player.id;
        health.currentHealth = _player.health;
        health.healthChanged.Emit({health.maxHealth, health.currentHealth, 0.f});
    }
    else if (_player.health < health.currentHealth)
        health.Damage(health.currentHealth - _player.health);
    else if (_player.health > health.currentHealth)
    {
        if (health.IsAlive())
            health.Heal(_player.health - health.currentHealth);
        else
        {
            health.Revive(_player.health);
            PlayCue("respawn", respawnSound);
        }
    }
}

void PlayerFeedback::Show(const Player *_player, bool _visible)
{
    if (!_player)
        m_observedPlayer = 0;
    else
        SyncHealth(*_player);

    const float blind = _player && _player->health > 0 ? _player->blind : 0.f;
    if (sharkOverlay)
    {
        const bool showShark = _visible && blind > 0;
        if (sharkOverlay.IsActive() != showShark)
            TracePresentation(showShark ? "{\"event\":\"shark_hud\",\"active\":true}"
                                        : "{\"event\":\"shark_hud\",\"active\":false}");
        sharkOverlay.SetActive(showShark);
        sharkOverlay.GetComponent<Sprite2D>().color.a = Clamp01(blind * 4.f);
    }

    if (damageOverlay)
    {
        const float flash = entity.GetComponent<SuperPupUtilities::Helper::Timer>().timeLeft;
        damageOverlay.SetActive(_player && _visible && (blind > 0 || flash > 0));
        damageOverlay.GetComponent<Sprite2D>().color =
            blind > 0 ? Color(.015f, .04f, .07f, Min(.55f, blind * 2))
                      : Color(.8f, .015f, .025f, flash * 1.3f);
    }
}

void RegisterPlayerFeedbackScript(App &_app)
{
    Canis::EditorExports<RigTheMap::PlayerFeedback>::Register(playerFeedbackConfig);
    DEFAULT_CONFIG(playerFeedbackConfig, PlayerFeedback);
    playerFeedbackConfig.DEFAULT_DRAW_INSPECTOR(PlayerFeedback);
    _app.RegisterScript(playerFeedbackConfig);
}

DEFAULT_UNREGISTER_SCRIPT(playerFeedbackConfig, PlayerFeedback)
} // namespace RigTheMap
