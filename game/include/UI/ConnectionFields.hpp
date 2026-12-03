#pragma once

#include <Canis/Entity.hpp>
#include <string>

namespace Canis
{
class App;
}

class ConnectionFields : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "ConnectionFields";

    CANIS_EDITOR_EXPORT std::string playerName = "Player";
    CANIS_EDITOR_EXPORT std::string hostAddress = "127.0.0.1";
    CANIS_EDITOR_EXPORT std::string relayAddress;
    CANIS_EDITOR_EXPORT std::string port = "7777";
    CANIS_EDITOR_EXPORT std::string joinCode;
};

void RegisterConnectionFieldsScript(Canis::App &_app);
void UnRegisterConnectionFieldsScript(Canis::App &_app);
