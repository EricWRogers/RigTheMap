#include <SuperPupUtilities/Platformer/BreakableBrick.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/Scene.hpp>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;
    void BreakableBrick::Break()
    {
        if (m_broken)
            return;

        m_broken = true;

        AudioManager::PlaySFX(breakSound, 0.4f);

        if (!breakEffectPrefab.Empty())
        {
            auto root = entity.scene.Instantiate(breakEffectPrefab);
            const auto position = entity.GetComponent<Transform>().GetGlobalPosition() + Vector3(0, 0.375f, 0);

            if (root.size() > 0)
            {
                if (auto* transform = root[0]->TryGetComponent<Transform>())
                    transform->position += position;
            }
        }
        else
        {
            Debug::Warning("BreakableBrick is missing breakEffectPrefab");
        }

        entity.Destroy();
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::BreakableBrick
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::BreakableBrick>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::BreakableBrick, breakSound);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::BreakableBrick, breakEffectPrefab);
    RegisterSignalAction(scriptConf, "Break", static_cast<void(SuperPupUtilities::Platformer::BreakableBrick::*)()>(&SuperPupUtilities::Platformer::BreakableBrick::Break));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::BreakableBrick
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterBreakableBrickScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::BreakableBrick>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::BreakableBrick);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::BreakableBrick);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, BreakableBrick)
}
