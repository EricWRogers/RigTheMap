#pragma once

#include <Construction/Construction.hpp>
#include <Canis/NetworkRequest.hpp>
#include <optional>

class Simulation;

struct ConstructionAim
{
    int kind = 0;
    Vec3 point{0};
};

class ConstructionRules
{
  public:
    static void BindRequests(Canis::NetworkRequestRouter<Simulation> &_router);
    static bool Select(const Simulation &_match, Player &_player, int _kind);
    static bool Scroll(const Simulation &_match, Player &_player, int _direction);
    static bool Rotate(const Simulation &_match, Player &_player, int _direction);
    static bool Place(Simulation &_match, Player &_player, std::optional<ConstructionAim> _aim = {});
    static std::optional<Block> Preview(const Simulation &_match, const Player &_player);

  private:
    static std::optional<Block> Resolve(const Simulation &_match, const Player &_player, int _kind,
                                        Vec3 _origin, Vec3 _direction,
                                        std::optional<float> _requestedDistance);
};
