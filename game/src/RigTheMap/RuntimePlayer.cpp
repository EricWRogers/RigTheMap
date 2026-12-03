#include <Canis/Window.hpp>
#include <RigTheMap/Runtime.hpp>
#include <cstdlib>

namespace RigTheMap
{
using namespace Canis;


void Runtime::UpdatePlayer(std::uint32_t _id, float _dt)
{
    auto &state = m_game.state;
    auto &window = m_app.scene.GetWindow();
    bool active = state.phase == Phase::Build || state.phase == Phase::Fight;
    if (int(state.phase) != m_previousPhase)
    {
        m_previousPhase = int(state.phase);
        m_menu = !active;
        if (active)
        {
            OpenScreen(Screen::Gameplay);
            if (state.players.count(_id))
                m_yaw = state.players.at(_id).input.yaw;
        }
        else if (state.phase == Phase::Over)
            OpenScreen(Screen::Results);
        else if (!m_game.net.IsOffline())
            OpenScreen(Screen::Lobby);
    }
    if (active && state.players.contains(_id))
    {
        auto *controller = m_view.Controller();
        const auto &pressed = controller->Input();
        if (!m_menu)
        {
            const auto look = controller->ApplyLook({m_yaw, m_pitch}, _dt);
            m_yaw = look.x;
            m_pitch = look.y;
        }
        const auto move = m_menu ? Vector2(0.0f) : pressed.move;
        const bool fighting = state.phase == Phase::Fight;
        const Detail::MoveIntent intent{move.y, move.x, m_yaw, m_pitch, !m_menu && fighting && pressed.fire,
                                        !m_menu && pressed.jump, !m_menu && pressed.sprint};
        if (m_game.net.IsClient())
            m_game.StageInput(intent);
        else
            Send("input", FormatInput(intent));
        if (!m_menu)
        {
            if (pressed.reload)
                Send("reload");
            if (pressed.primary)
                Send("slot", "0");
            if (pressed.secondary)
                Send("slot", "1");
            if (state.phase == Phase::Build)
            {
                if (pressed.selection != 0)
                    Send("scroll", std::to_string(pressed.selection));
                Send("rotate", std::to_string(pressed.rotation));
                if (pressed.place)
                {
                    auto *tool = m_view.BuildTool();
                    if (tool)
                    {
                        m_placementNotice =
                            tool->PlacementProblem(state, state.players.at(_id), {m_yaw, m_pitch});
                        m_placementNoticeTime = tool->noticeSeconds;
                        if (m_placementNotice.empty())
                            Send("place");
                    }
                }
            }
        }
    }
    else if (m_game.net.IsClient())
        m_game.StageInput({});
    window.LockMouse(active && state.players.contains(_id) && !m_menu && !m_demo &&
                     !std::getenv("RTM_REPORT"));
}

} // namespace RigTheMap
