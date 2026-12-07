#include <Simulation.hpp>
#include <Construction/ConstructionRules.hpp>
#include <sstream>

using namespace Canis;
using namespace Detail;

namespace
{
template <class... T> bool Parse(const std::string &_s, T &..._values)
{
    std::istringstream in(_s);
    if (!(in >> ... >> _values))
        return false;
    in >> std::ws;
    return in.eof();
}
}

bool Simulation::Action(uint32_t _sender, std::string_view _action, const std::string &_data)
{
    if (_data.size() > 160 || _action.size() > 16 || !players.count(_sender))
        return false;
    auto &player = players.at(_sender);
    if (_action == "ready")
        return (_data == "0" || _data == "1") && SetReady(player, _data == "1");
    if (_action == "team")
    {
        int team;
        return Parse(_data, team) && SelectTeam(player, team);
    }
    if (_action == "return")
        return _data.empty() && ReturnToLobby(_sender);
    if (_action == "start")
        return _data.empty() && StartMatch(_sender);
    if (phase != Phase::Build && phase != Phase::Fight)
        return false;
    if (player.health <= 0)
        return false;
    if (_action == "input")
    {
        MoveIntent i;
        int f, j, s;
        if (!Parse(_data, i.forward, i.strafe, i.yaw, i.pitch, f, j, s) || !IsFinite(i.forward) ||
            !IsFinite(i.strafe) || !IsFinite(i.yaw) || !IsFinite(i.pitch) || Abs(i.forward) > 1 ||
            Abs(i.strafe) > 1 || Abs(i.yaw) > 6.284f || Abs(i.pitch) > 1.5f || f < 0 ||
            f > 1 || j < 0 || j > 1 || s < 0 || s > 1)
            return false;
        i.fire = f;
        i.jump = j;
        i.sprint = s;
        player.input = i;
        return true;
    }
    if (_action == "reload")
        return _data.empty() && Reload(player);
    if (_action == "weapon")
    {
        int weapon;
        return Parse(_data, weapon) && SelectWeapon(player, weapon);
    }
    if (_action == "building" || _action == "scroll" || _action == "rotate")
    {
        int value;
        if (!Parse(_data, value))
            return false;
        if (_action == "building")
            return ConstructionRules::Select(*this, player, value);
        if (_action == "scroll")
            return ConstructionRules::Scroll(*this, player, value);
        return ConstructionRules::Rotate(*this, player, value);
    }
    if (_action == "slot")
    {
        int n;
        if (!Parse(_data, n) || n < 0 || n > 1 || (phase == Phase::Build && n == 1))
            return false;
        return SelectWeapon(player, n == 0 ? player.primary : pistolWeapon);
    }
    if (_action == "place")
    {
        if (_data.empty())
            return ConstructionRules::Place(*this, player);

        // Explicit aim is supported by the headless game probes.
        ConstructionAim aim;
        if (!Parse(_data, aim.kind, aim.point.x, aim.point.y, aim.point.z))
        {
            aim.point.y = 0;
            if (!Parse(_data, aim.kind, aim.point.x, aim.point.z))
                return false;
        }
        return ConstructionRules::Place(*this, player, aim);
    }
    return false;
}
