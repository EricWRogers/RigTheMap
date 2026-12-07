#include <Player/MatchHealth.hpp>
#include <limits>

using namespace Canis;

namespace
{
void AddStat(int &_value, int _amount)
{
    _value = _value > std::numeric_limits<int>::max() - _amount ? std::numeric_limits<int>::max()
                                                                : _value + _amount;
}
}

void MatchHealth::Damage(Player &_player, float _amount, Phase _phase, const RulesConfig &_rules,
                         Player *_attacker)
{
    if (_player.health <= 0 || _amount <= 0 ||
        (_attacker && (_phase != Phase::Fight || _player.team == _attacker->team)))
        return;

    _player.health = Max(0.f, _player.health - _amount);
    if (_player.health > 0)
        return;

    Die(_player, _phase, _rules);
    _player.hammerWindup = 0;
    if (_attacker)
    {
        AddStat(_attacker->kills, 1);
        AddStat(_attacker->points, 6);
    }
}

void MatchHealth::SpikeDamage(Player &_player, float _amount, const RulesConfig &_rules)
{
    _player.health = Max(0.f, _player.health - _amount);
    if (_player.health == 0)
        Die(_player, Phase::Fight, _rules);
}

void MatchHealth::Fall(Player &_player, Phase _phase, const RulesConfig &_rules)
{
    _player.health = 0;
    Die(_player, _phase, _rules);
}

void MatchHealth::Die(Player &_player, Phase _phase, const RulesConfig &_rules)
{
    AddStat(_player.deaths, 1);
    AddStat(_player.points, 3);
    if (_phase == Phase::Fight)
        --_player.lives;
    else
        _player.lives = _rules.lives;
    _player.respawn = _rules.respawnSeconds;
    _player.input = {};
}
