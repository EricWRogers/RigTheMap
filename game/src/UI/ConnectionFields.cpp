#include <Canis/ConfigHelper.hpp>
#include <UI/ConnectionFields.hpp>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN ConnectionFields
template<> void Canis::EditorExports<ConnectionFields>::Register(Canis::ScriptConf& connectionFieldsConfig)
{
    REGISTER_PROPERTY(connectionFieldsConfig, ConnectionFields, playerName);
    REGISTER_PROPERTY(connectionFieldsConfig, ConnectionFields, hostAddress);
    REGISTER_PROPERTY(connectionFieldsConfig, ConnectionFields, relayAddress);
    REGISTER_PROPERTY(connectionFieldsConfig, ConnectionFields, port);
    REGISTER_PROPERTY(connectionFieldsConfig, ConnectionFields, joinCode);
}
// CANIS EDITOR EXPORTS END ConnectionFields
namespace
{
ScriptConf connectionFieldsConfig;
}

void RegisterConnectionFieldsScript(App &_app)
{
    Canis::EditorExports<ConnectionFields>::Register(connectionFieldsConfig);
    DEFAULT_CONFIG(connectionFieldsConfig, ConnectionFields);
    connectionFieldsConfig.DEFAULT_DRAW_INSPECTOR(ConnectionFields);
    _app.RegisterScript(connectionFieldsConfig);
}

DEFAULT_UNREGISTER_SCRIPT(connectionFieldsConfig, ConnectionFields)
