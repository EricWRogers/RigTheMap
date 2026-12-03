#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/Player/PlayerRig.hpp>
#include <RigTheMap/Gameplay.hpp>
using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::PlayerRig
template<> void Canis::EditorExports<RigTheMap::PlayerRig>::Register(Canis::ScriptConf& rigConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(rigConfig, RigTheMap::PlayerRig, camera);
    REGISTER_PROPERTY(rigConfig, RigTheMap::PlayerRig, eyeHeight);
}
// CANIS EDITOR EXPORTS END RigTheMap::PlayerRig
namespace RigTheMap
{
namespace
{
ScriptConf rigConfig;
}

void PlayerRig::Aim(const Vector3 *_feet, Vector2 _look)
{
    if (!camera)
        return;
    auto &transform = camera.GetComponent<Transform>();
    if (_feet)
    {
        transform.position = *_feet + Vector3(0, eyeHeight, 0);
        transform.LookAt(transform.position + Detail::Aim(_look.x, _look.y));
    }
    else
    {
        transform.position = {12, 9, 16};
        transform.LookAt({0, 0, 0});
    }
}

void RegisterPlayerRigScript(App &_app)
{
    Canis::EditorExports<RigTheMap::PlayerRig>::Register(rigConfig);
    DEFAULT_CONFIG(rigConfig, PlayerRig);
    rigConfig.DEFAULT_DRAW_INSPECTOR(PlayerRig);
    _app.RegisterScript(rigConfig);
}

DEFAULT_UNREGISTER_SCRIPT(rigConfig, PlayerRig)
} // namespace RigTheMap
