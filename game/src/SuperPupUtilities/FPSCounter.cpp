#include <SuperPupUtilities/FPSCounter.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

namespace SuperPupUtilities
{
    void FPSCounter::Create() {}

    void FPSCounter::Ready() {}

    void FPSCounter::Destroy() {}

    void FPSCounter::Update(float _dt)
    {
        if (!entity.HasComponents<RectLayout, Text>())
            return;

        RectLayout& rect = entity.GetComponent<RectLayout>();
        Text& text = entity.GetComponent<Text>();

        text.text = ("FPS: " + std::to_string((int)entity.scene.app->FPS()));
    }

}

// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::FPSCounter
template<> void Canis::EditorExports<SuperPupUtilities::FPSCounter>::Register(Canis::ScriptConf& fpsCounterConf)
{
    using namespace SuperPupUtilities;
    REGISTER_PROPERTY(fpsCounterConf, SuperPupUtilities::FPSCounter, moveForce);
    REGISTER_PROPERTY(fpsCounterConf, SuperPupUtilities::FPSCounter, jumpImpulse);
    REGISTER_PROPERTY(fpsCounterConf, SuperPupUtilities::FPSCounter, groundCheckDistance);
    REGISTER_PROPERTY(fpsCounterConf, SuperPupUtilities::FPSCounter, groundCollisionMask);
    REGISTER_PROPERTY(fpsCounterConf, SuperPupUtilities::FPSCounter, pickupRadius);
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::FPSCounter
namespace SuperPupUtilities
{
    ScriptConf fpsCounterConf = {};

    void RegisterFPSCounterScript(App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::FPSCounter>::Register(fpsCounterConf);
        DEFAULT_CONFIG_AND_REQUIRED(fpsCounterConf, SuperPupUtilities::FPSCounter, RectLayout);

        fpsCounterConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::FPSCounter);

        _app.RegisterScript(fpsCounterConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(fpsCounterConf, FPSCounter)

}
