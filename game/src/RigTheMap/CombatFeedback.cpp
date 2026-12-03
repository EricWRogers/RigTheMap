#include "PresentationSupport.hpp"

#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/CombatFeedback.hpp>
#include <RigTheMap/EffectEmitter.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/Simulation.hpp>
#include <RigTheMap/Weapons/WeaponController.hpp>
#include <RigTheMap/WorldActors.hpp>
#include <sstream>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::CombatFeedback
template<> void Canis::EditorExports<RigTheMap::CombatFeedback>::Register(Canis::ScriptConf& combatFeedbackConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, muzzle);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, tracer);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, decal);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, surfaceImpact);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, playerImpact);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, impactSound);
    REGISTER_PROPERTY(combatFeedbackConfig, RigTheMap::CombatFeedback, sharkImpactSound);
}
// CANIS EDITOR EXPORTS END RigTheMap::CombatFeedback
namespace RigTheMap
{
namespace
{
ScriptConf combatFeedbackConfig;
}

CombatFeedback::CombatFeedback(Entity &_entity)
    : ScriptableEntity(_entity), m_effects(_entity.scene, *this)
{
}

void CombatFeedback::Destroy()
{
    m_effects.Reset();
}

void CombatFeedback::Show(const Simulation &_match, const MatchAssets &_assets, const Player *_localPlayer,
                          WorldActors &_actors, WeaponController &_weapon, float _deltaTime)
{
    const auto &events = _match.combatEvents;
    if (m_lastSerial && (events.empty() || events.back().serial < m_lastSerial))
    {
        m_effects.Reset();
        m_lastSerial = 0;
    }

    for (const auto &event : events)
    {
        if (event.serial <= m_lastSerial)
            continue;
        m_lastSerial = event.serial;
        const bool localShot = _localPlayer && event.shooter == _localPlayer->id;
        auto barrel = localShot ? _weapon.Muzzle(event.weapon) : _actors.Muzzle(event.shooter, event.weapon);
        const auto *marker = barrel.TryGetComponent<Transform>();
        const auto position = marker ? marker->GetGlobalPosition() : event.origin;
        // The victim already gets first-person damage feedback. A world
        // impact on their own capsule can fill the camera, especially for pellet hits.
        const bool showPlayerImpact = !_localPlayer || event.target != _localPlayer->id;
        m_effects.Play(event, position, showPlayerImpact);
        if (event.startsShot)
        {
            if (marker)
            {
                EffectEmitter::Spawn(entity.scene, muzzle, position, marker->GetGlobalRotation());
                if (IsPresentationTracing())
                    TracePresentation("{\"event\":\"weapon_muzzle\",\"slot\":" + std::to_string(event.weapon) +
                                      ",\"local\":" + (localShot ? "true}" : "false}"));
            }
            if (localShot)
            {
                _weapon.Recoil();
                PlayCue("fire", _assets.weaponLoadout[event.weapon].fireSound);
                if (event.hit == CombatHit::World || event.hit == CombatHit::Construction)
                    PlayCue("surface-impact", impactSound);
            }
        }
        if (event.kind == CombatEventKind::HammerSwing)
        {
            if (localShot)
                _weapon.BeginSwing(_localPlayer->weapon.cooldown);
            else if (const auto shooter = _match.players.find(event.shooter); shooter != _match.players.end())
                _actors.BeginSwing(event.shooter, shooter->second.weapon.cooldown);
        }
        if (localShot && event.kind == CombatEventKind::HammerImpact)
            PlayCue("hammer-impact", _assets.weaponLoadout[event.weapon].fireSound);
        if (_localPlayer && event.kind == CombatEventKind::SharkImpact && event.hit == CombatHit::Player &&
            event.target == _localPlayer->id)
            PlayCue("shark-impact", sharkImpactSound);
        if (localShot && event.hit == CombatHit::Player)
        {
            const auto target = _match.players.find(event.target);
            hitConfirmed.Emit(target != _match.players.end() && target->second.health <= 0);
        }
    }

    m_effects.Update(_deltaTime);
    if (IsPresentationTracing())
        TraceEffects();
}

void CombatFeedback::TraceEffects() const
{
    const auto stats = m_effects.GetStats();
    std::ostringstream sample;
    sample << "{\"event\":\"combat_fx\",\"shots\":" << stats.shots << ",\"impacts\":" << stats.impacts
           << ",\"bullets\":" << stats.activeBullets << ",\"decals\":" << stats.activeDecals
           << ",\"entities\":" << stats.ownedEntities << "}";
    TracePresentation(sample.str());

    for (const auto &bullet : m_effects.Samples())
    {
        std::ostringstream line;
        line << "{\"event\":\"bullet_trail\",\"serial\":" << bullet.serial << ",\"head\":["
             << bullet.head.x << ',' << bullet.head.y << ',' << bullet.head.z << "],\"tail\":["
             << bullet.tail.x << ',' << bullet.tail.y << ',' << bullet.tail.z
             << "],\"damage\":" << bullet.damage << "}";
        TracePresentation(line.str());
    }
}

void RegisterCombatFeedbackScript(App &_app)
{
    Canis::EditorExports<RigTheMap::CombatFeedback>::Register(combatFeedbackConfig);
    DEFAULT_CONFIG(combatFeedbackConfig, CombatFeedback);
    combatFeedbackConfig.DEFAULT_DRAW_INSPECTOR(CombatFeedback);
    _app.RegisterScript(combatFeedbackConfig);
}

DEFAULT_UNREGISTER_SCRIPT(combatFeedbackConfig, CombatFeedback)
} // namespace RigTheMap
