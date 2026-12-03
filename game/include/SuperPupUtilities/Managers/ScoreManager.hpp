#pragma once

#include <Canis/Components.hpp>
#include <Canis/Signal.hpp>

namespace Canis
{
    class App;
}

namespace SuperPupUtilities::Managers
{
    struct ScoreInfo
    {
        int score;
        int delta;
        glm::vec3 location;
    };

    class ScoreManager : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Managers::ScoreManager";
        static ScoreManager* instance;

        CANIS_EDITOR_EXPORT Canis::Signal<ScoreInfo> updateScore;

        explicit ScoreManager(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}

        void Create() override;
        void Ready() override;
        void Destroy() override;
        void Update(float _dt) override;

        int GetScore() const { return m_score; }
        int GetMultiplier() const { return m_multiplier; }

        CANIS_EDITOR_EXPORT void AddPoints(int _amount);
        CANIS_EDITOR_EXPORT void AddPoints(int _amount, glm::vec3 _location);
        CANIS_EDITOR_EXPORT void ResetScore();

    private:
        int m_score = 0;
        int m_multiplier = 1;
    };

    void RegisterScoreManagerScript(Canis::App& _app);
    void UnRegisterScoreManagerScript(Canis::App& _app);
}
