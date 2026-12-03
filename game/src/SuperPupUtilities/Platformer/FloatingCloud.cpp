#include <SuperPupUtilities/Platformer/FloatingCloud.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>
#include <cmath>

namespace SuperPupUtilities::Platformer
{
    using namespace Canis;

    void FloatingCloud::Ready() {
        m_height = entity.GetComponent<Transform>().position.y;
    }

    void FloatingCloud::Update(float _dt)
    {
        if (!entity.HasComponent<Transform>())
            return;

        m_time += _dt;

        float height = m_height + Sin(m_time * frequency) * amplitude;
        entity.GetComponent<Transform>().position.y = height;
    }

}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Platformer::FloatingCloud
template<> void Canis::EditorExports<SuperPupUtilities::Platformer::FloatingCloud>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Platformer;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::FloatingCloud, amplitude);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Platformer::FloatingCloud, frequency);
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Platformer::FloatingCloud
namespace SuperPupUtilities::Platformer
{
    namespace { Canis::ScriptConf scriptConf = {}; }

    void RegisterFloatingCloudScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Platformer::FloatingCloud>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Platformer::FloatingCloud);
        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Platformer::FloatingCloud);
        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, FloatingCloud)
}
