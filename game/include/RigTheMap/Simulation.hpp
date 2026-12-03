#pragma once
#include <RigTheMap/CombatEvent.hpp>
#include <RigTheMap/Construction/Construction.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/Player/Player.hpp>
#include <RigTheMap/Rounds.hpp>
#include <RigTheMap/Weapons/Weapons.hpp>
#include <functional>
#include <map>
#include <optional>
#include <random>
#include <string_view>
#include <vector>
namespace RigTheMap
{
class Simulation
{
  public:
    RulesConfig config;
    std::array<Building, buildings.size()> buildingRules = buildings;
    std::array<WeaponData, weapons.size()> weaponRules = weapons;
    RigTheMap::Detail::MovementConfig movement;
    std::map<uint32_t, Player> players;
    std::vector<Block> blocks;
    std::vector<Projectile> projectiles;
    std::vector<CombatEvent> combatEvents;
    Phase phase = Phase::Lobby;
    int round = 1, wins[2] = {0, 0}, winner = -1;
    float remaining = 0;
    // Optional engine geometry query returns distance to closest world surface.
    std::function<float(Vec3, Vec3, float)> worldRay;
    std::function<Vec3(Vec3, Vec3, float)> worldNormal;
    std::function<Vec3(Vec3, Vec3)> worldMove;
    std::array<std::vector<Vec3>, 2> spawns{{
        {maps.front().teamSpawns[0].begin(), maps.front().teamSpawns[0].end()},
        {maps.front().teamSpawns[1].begin(), maps.front().teamSpawns[1].end()}}};
    std::string mapName{maps.front().name};
    void Seed(uint32_t _value)
    {
        m_random.seed(_value);
    }
    bool ConfigureMap(std::string_view _name);
    bool Add(uint32_t _id, const std::string &_name);
    void Remove(uint32_t _id);
    bool Action(uint32_t _sender, const std::string &_action, const std::string &_payload);
    void Tick(float _dt);
    void PredictMovement(Player &_player, float _dt) const;
    std::optional<Block> PreviewPlacement(const Player &_player) const;
    std::string Snapshot() const;
    bool Restore(const std::string &_data);

  private:
    std::mt19937 m_random{1};
    std::uint64_t m_nextCombatSerial = 1;
    void RecordCombat(Player &, Vec3 _direction, float _distance, Player *_target,
                      CombatEventKind _kind = CombatEventKind::Shot, bool _startsShot = false);
    void StrikeHammer(Player &);
    void Spawn(Player &_p);
    void ResetPlayers();
    void Shoot(Player &_p);
    Player::Surface SurfaceAt(const Player &_player) const;
    void MovePlayer(Player &_player, Player::Surface _surface, float _dt) const;
    void ResolveBlock(Player &_player, const Block &_block, Vec3 _old) const;
    void Damage(Player &_target, float _amount, Player *_attacker = nullptr);
    Player *RayPlayer(uint32_t _shooter, Vec3 _origin, Vec3 _direction, float &_distance, float _radius = 0);
    float GeometryRay(Vec3 _origin, Vec3 _direction, float _distance, float _radius = 0) const;
    std::optional<Block> ResolvePlacement(const Player &_player, int _kind, Vec3 _origin, Vec3 _direction,
                                          std::optional<float> _requestedDistance) const;
    void CheckWinner();
    void PushCombatEvent(CombatEvent _event);
};
} // namespace RigTheMap
