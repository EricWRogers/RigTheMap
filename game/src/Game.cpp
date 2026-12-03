#include <Game.hpp>
#include <InputActions.generated.hpp>
#include <Canis/Canis.hpp>
#include <Canis/InputManager.hpp>

#include <Canis/App.hpp>
#include <Canis/Debug.hpp>

#include <RigTheMap/Runtime.hpp>
#include <RegisterScripts.generated.hpp>

using namespace Canis;

extern "C"
{
    void* GameInit(void* _app)
    {
        App& app = *static_cast<App*>(_app);
        RegisterGeneratedScripts(app);
        auto& input = app.scene.GetInputManager();
        std::string inputError;
        if (!input.Actions().RegisterSchema(GeneratedInput::Schema(), inputError) ||
            !input.Actions().Load(GetProjectConfig().inputAsset, inputError))
            Debug::Error("Input initialization failed: %s", inputError.c_str());
        if (!input.Actions().LoadOverrides(InputUserOverridesPath(), inputError))
            Debug::Warning("Input overrides reset: %s", inputError.c_str());
        input.EnableMap(InputMap::Gameplay);
        input.EnableMap(InputMap::UI);

        Debug::Log("Game initialized.");
        return new RigTheMap::Runtime(app);
    }

    void GameUpdate(void* _app, float _deltaTime, void* _data)
    {
        (void)_app;
        static_cast<RigTheMap::Runtime*>(_data)->Update(_deltaTime);
    }

    void GameShutdown(void* _app, void* _data)
    {
        App& app = *static_cast<App*>(_app);
        delete static_cast<RigTheMap::Runtime*>(_data);
        app.scene.GetInputManager().actionInputProvider = {};
        app.scene.GetInputManager().Actions().UnregisterSchema();
        UnRegisterGeneratedScripts(app);

        Debug::Log("Game shutdown.");
    }
}
