#include <Simulation.hpp>
#include <MatchDirector.hpp>

using namespace Canis;

void Simulation::Tick(float _dt)
{
    if (!IsFinite(_dt) || _dt <= 0 || _dt > .1f)
        return;
    m_combatClock += _dt;
    if (phase == Phase::Lobby || phase == Phase::Over)
        return;
    MatchDirector::AdvanceBuild(*this, _dt);
    for (auto &[id, player] : players)
        UpdatePlayer(player, _dt);
    UpdateProjectiles(_dt);
    if (phase == Phase::Fight)
        MatchDirector::CheckWinner(*this);
}
