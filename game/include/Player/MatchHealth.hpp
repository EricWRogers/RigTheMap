#pragma once

#include <Player/Player.hpp>
#include <Rounds.hpp>

class MatchHealth
{
  public:
    static void Damage(Player &_player, float _amount, Phase _phase, const RulesConfig &_rules,
                       Player *_attacker);
    static void SpikeDamage(Player &_player, float _amount, const RulesConfig &_rules);
    static void Fall(Player &_player, Phase _phase, const RulesConfig &_rules);

  private:
    static void Die(Player &_player, Phase _phase, const RulesConfig &_rules);
};
