#pragma once

#include <Canis/NetworkEntity.hpp>
#include <Canis/Math.hpp>

struct Block;
struct Player;

class HealthPickup : public Canis::NetworkEntity
{
  public:
    using Canis::NetworkEntity::NetworkEntity;
    static constexpr const char *ScriptName = "HealthPickup";

    CANIS_EDITOR_EXPORT float bobHeight = .06f;
    CANIS_EDITOR_EXPORT float spinSpeed = 1.f;

    Canis::NetworkField<bool> available{true};
    CANIS_EDITOR_EXPORT Canis::Signal<> collected;

    static void TryCollect(Player &_player, Block &_block);
    void OnNetworkSpawn() override;
    void ApplyAvailability(bool _available);
    void Update(float _deltaTime) override;

  private:
    Canis::Vector3 m_spawnPosition{0};
    float m_age = 0;
};

void RegisterHealthPickupScript(Canis::App &_app);
void UnRegisterHealthPickupScript(Canis::App &_app);
