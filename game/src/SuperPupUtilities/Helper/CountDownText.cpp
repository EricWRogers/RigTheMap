#include <SuperPupUtilities/Helper/CountDownText.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

#include <SuperPupUtilities/Helper/Timer.hpp>

namespace SuperPupUtilities::Helper
{
    void CountDownText::Create() {}

    void CountDownText::Ready() {
        if (textEntity == nullptr || !textEntity.HasComponent<Text>())
            return;

        m_textHeader = textEntity.GetComponent<Text>().text;
    }

    void CountDownText::Destroy() {}

    void CountDownText::Update(float _dt) {
        if (timerEntity == nullptr || textEntity == nullptr ||
            !timerEntity.HasComponent<Timer>() || !textEntity.HasComponent<Text>())
            return;

        std::string time = std::to_string(int(std::ceil(timerEntity.GetComponent<Timer>().timeLeft)));

        textEntity.GetComponent<Text>().SetText(m_textHeader + time);
    }

    void CountDownText::StartCountDownTimer() {
        if (timerEntity == nullptr || !timerEntity.HasComponent<Timer>())
            return;

        timerEntity.GetComponent<Timer>().Start();
    }

}

// CANIS EDITOR EXPORTS BEGIN SuperPupUtilities::Helper::CountDownText
template<> void Canis::EditorExports<SuperPupUtilities::Helper::CountDownText>::Register(Canis::ScriptConf& scriptConf)
{
    using namespace SuperPupUtilities::Helper;
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Helper::CountDownText, timerEntity);
    REGISTER_PROPERTY(scriptConf, SuperPupUtilities::Helper::CountDownText, textEntity);
    RegisterSignalAction(scriptConf, "StartCountDownTimer", static_cast<void(SuperPupUtilities::Helper::CountDownText::*)()>(&SuperPupUtilities::Helper::CountDownText::StartCountDownTimer));
}
// CANIS EDITOR EXPORTS END SuperPupUtilities::Helper::CountDownText
namespace SuperPupUtilities::Helper
{
    namespace
    {
        Canis::ScriptConf scriptConf = {};
    }

    void RegisterCountDownTextScript(Canis::App& _app)
    {
        Canis::EditorExports<SuperPupUtilities::Helper::CountDownText>::Register(scriptConf);
        DEFAULT_CONFIG(scriptConf, SuperPupUtilities::Helper::CountDownText);

        scriptConf.DEFAULT_DRAW_INSPECTOR(SuperPupUtilities::Helper::CountDownText);

        _app.RegisterScript(scriptConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(scriptConf, CountDownText)

}
