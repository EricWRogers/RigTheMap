#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/EffectEmitter.hpp>
#include <RigTheMap/Weapons/SharkView.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::SharkView
template<> void Canis::EditorExports<RigTheMap::SharkView>::Register(Canis::ScriptConf& sharkViewConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(sharkViewConfig, RigTheMap::SharkView, trail);
    REGISTER_PROPERTY(sharkViewConfig, RigTheMap::SharkView, trailInterval);
    REGISTER_PROPERTY(sharkViewConfig, RigTheMap::SharkView, wiggleSpeed);
    REGISTER_PROPERTY(sharkViewConfig, RigTheMap::SharkView, wiggleAngle);
}
// CANIS EDITOR EXPORTS END RigTheMap::SharkView
namespace RigTheMap
{
namespace
{
ScriptConf sharkViewConfig;
}

void SharkView::Move(Vector3 _position, Vector3 _direction, float _deltaTime)
{
    m_age += _deltaTime;
    auto &transform = entity.GetComponent<Transform>();
    transform.position = _position;
    transform.LookAt(_position + _direction);
    transform.rotation *= AngleAxis(Sin(m_age * wiggleSpeed) * wiggleAngle, {0, 1, 0});

    m_trailCooldown -= _deltaTime;
    if (trailInterval <= 0 || m_trailCooldown > 0)
        return;
    m_trailCooldown = trailInterval;
    EffectEmitter::Spawn(entity.scene, trail, transform.position, transform.rotation);
}

void RegisterSharkViewScript(App &_app)
{
    Canis::EditorExports<RigTheMap::SharkView>::Register(sharkViewConfig);
    DEFAULT_CONFIG(sharkViewConfig, SharkView);
    sharkViewConfig.DEFAULT_DRAW_INSPECTOR(SharkView);
    _app.RegisterScript(sharkViewConfig);
}

DEFAULT_UNREGISTER_SCRIPT(sharkViewConfig, SharkView)
} // namespace RigTheMap
