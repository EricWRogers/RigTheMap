#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>
#include <Construction/Construction.hpp>
#include <Gameplay.hpp>
#include <Rounds.hpp>
#include <Weapons/Weapons.hpp>
#include <string>

namespace Canis
{
class App;
}

class Simulation;

struct WeaponSetup
{
    Canis::SceneAssetHandle viewmodel;
    Canis::AudioAssetHandle fireSound;
    Canis::AudioAssetHandle reloadSound;
    WeaponData rules{};
};

struct MatchAssets
{
    Canis::SceneAssetHandle mainMenu, lobby, player, hud, menu;
    Canis::AudioAssetHandle menuMusic, countdownSound;
    std::vector<Canis::SceneAssetHandle> maps, constructionPieces;
    std::array<Building, buildings.size()> buildingRules = buildings;
    std::array<WeaponSetup, weapons.size()> weaponLoadout;
    Detail::MovementConfig movement;
    RulesConfig rules;
};

class MatchDirector : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "MatchDirector";
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle mainMenu;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle lobby;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle player;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle hud;
    CANIS_EDITOR_EXPORT Canis::SceneAssetHandle menu;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle menuMusic;
    CANIS_EDITOR_EXPORT Canis::AudioAssetHandle countdownSound;
    CANIS_EDITOR_EXPORT std::vector<Canis::SceneAssetHandle> maps;
    CANIS_EDITOR_EXPORT std::vector<Canis::Entity> constructionDefinitions;
    CANIS_EDITOR_EXPORT std::vector<Canis::Entity> weaponDefinitions;
    CANIS_EDITOR_EXPORT float walkSpeed = 4.7f;
    CANIS_EDITOR_EXPORT float sprintSpeed = 9.4f;
    CANIS_EDITOR_EXPORT float gravity = -18;
    CANIS_EDITOR_EXPORT float jumpHeight = 1.2f;
    CANIS_EDITOR_EXPORT int lives = 3;
    CANIS_EDITOR_EXPORT int placements = 3;
    CANIS_EDITOR_EXPORT float buildSeconds = 40;
    CANIS_EDITOR_EXPORT float respawnSeconds = 5;
    CANIS_EDITOR_EXPORT std::string relayAddress = "127.0.0.1";
    CANIS_EDITOR_EXPORT std::string webRelayAddress;

    bool ReadAssets(MatchAssets &_assets) const;

    static bool Start(Simulation &_match, std::uint32_t _sender);
    static bool ReturnToLobby(Simulation &_match, std::uint32_t _sender);
    static void AdvanceBuild(Simulation &_match, float _deltaTime);
    static void CheckWinner(Simulation &_match);
    static void OnPlayersLeft(Simulation &_match);
};

void RegisterMatchDirectorScript(Canis::App &_app);
void UnRegisterMatchDirectorScript(Canis::App &_app);
