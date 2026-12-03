#pragma once

#include <Canis/Components.hpp>

namespace Canis
{
    class App;
}

namespace SuperPupUtilities::Helper
{
    class CountDownText : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Helper::CountDownText";

        CANIS_EDITOR_EXPORT Canis::Entity timerEntity = nullptr;
        CANIS_EDITOR_EXPORT Canis::Entity textEntity = nullptr;


        explicit CountDownText(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}

        void Create() override;
        void Ready() override;
        void Destroy() override;
        void Update(float _dt) override;

        CANIS_EDITOR_EXPORT void StartCountDownTimer();
    private:
        std::string m_textHeader = "Timeleft : ";
    };

    void RegisterCountDownTextScript(Canis::App& _app);
    void UnRegisterCountDownTextScript(Canis::App& _app);
}
