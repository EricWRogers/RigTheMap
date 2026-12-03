#include <SuperPupUtilities/Managers/ScoreManager.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

namespace SuperPupUtilities::Managers
{
    ScoreManager* ScoreManager::instance = nullptr;

    void ScoreManager::Create()
    {
        if (instance == nullptr)
            instance = this;

        m_multiplier = 1;
        m_score = 0;
    }

    void ScoreManager::Ready() {}

    void ScoreManager::Destroy()
    {
        if (instance == this)
            instance = nullptr;
    }

    void ScoreManager::Update(float _dt) {}

    void ScoreManager::AddPoints(int _amount)
    {
        AddPoints(_amount, glm::vec3(0.0f));
    }

    void ScoreManager::AddPoints(int _amount, glm::vec3 _location)
    {
        m_score += _amount * m_multiplier;
        updateScore.Emit(ScoreInfo{m_score, _amount, _location});
    }

    void ScoreManager::ResetScore()
    {
        m_multiplier = 1;
        m_score = 0;
        updateScore.Emit(ScoreInfo{0, 0, glm::vec3(0.0f)});
    }
}


// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Managers::ScoreManager
template<> void Canis::EditorExports<SuperPupUtilities::Managers::ScoreManager>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Managers;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Managers::ScoreManager, updateScore);
    RegisterSignalAction(scriptConf, "AddPoints (amount)", static_cast<void(SuperPupUtilities::Managers::ScoreManager::*)(int)>(&SuperPupUtilities::Managers::ScoreManager::AddPoints));
    RegisterSignalAction(scriptConf, "AddPoints (amount, location)", static_cast<void(SuperPupUtilities::Managers::ScoreManager::*)(int, glm::vec3)>(&SuperPupUtilities::Managers::ScoreManager::AddPoints), {"amount", "location"});
    RegisterSignalAction(scriptConf, "ResetScore", static_cast<void(SuperPupUtilities::Managers::ScoreManager::*)()>(&SuperPupUtilities::Managers::ScoreManager::ResetScore));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Managers::ScoreManager
namespace SuperPupUtilities::Managers
{
    namespace
    {
        Canis::ScriptConf scriptConf = {};
    }

    void RegisterScoreManagerScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Managers::ScoreManager>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Managers::ScoreManager);

        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Managers::ScoreManager);

        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, ScoreManager)
}
