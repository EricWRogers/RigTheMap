#include <Canis/ConfigHelper.hpp>
#include <RigTheMap/UI/ConnectionFields.hpp>

namespace RigTheMap
{
using namespace Canis;

}

// CANIS EDITOR EXPORTS BEGIN RigTheMap::ConnectionFields
template<> void Canis::EditorExports<RigTheMap::ConnectionFields>::Register(Canis::ScriptConf& connectionFieldsConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(connectionFieldsConfig, RigTheMap::ConnectionFields, playerName);
    REGISTER_PROPERTY(connectionFieldsConfig, RigTheMap::ConnectionFields, hostAddress);
    REGISTER_PROPERTY(connectionFieldsConfig, RigTheMap::ConnectionFields, relayAddress);
    REGISTER_PROPERTY(connectionFieldsConfig, RigTheMap::ConnectionFields, port);
    REGISTER_PROPERTY(connectionFieldsConfig, RigTheMap::ConnectionFields, joinCode);
}
// CANIS EDITOR EXPORTS END RigTheMap::ConnectionFields
namespace RigTheMap
{
namespace
{
ScriptConf connectionFieldsConfig;
}

void RegisterConnectionFieldsScript(App &_app)
{
    EditorExports<ConnectionFields>::Register(connectionFieldsConfig);
    Canis::EditorExports<RigTheMap::ConnectionFields>::Register(connectionFieldsConfig);
    DEFAULT_CONFIG(connectionFieldsConfig, ConnectionFields);
    connectionFieldsConfig.DEFAULT_DRAW_INSPECTOR(ConnectionFields);
    _app.RegisterScript(connectionFieldsConfig);
}

DEFAULT_UNREGISTER_SCRIPT(connectionFieldsConfig, ConnectionFields)
} // namespace RigTheMap
