#include <Canis/ConfigHelper.hpp>
#include <Canis/Components.hpp>
#include <Construction/HealthPickup.hpp>
#include <Construction/Construction.hpp>

using namespace Canis;


// CANIS EDITOR EXPORTS BEGIN HealthPickup
template<> void Canis::EditorExports<HealthPickup>::Register(Canis::ScriptConf& pickupConfig)
{
    REGISTER_PROPERTY(pickupConfig, HealthPickup, bobHeight);
    REGISTER_PROPERTY(pickupConfig, HealthPickup, spinSpeed);
    REGISTER_PROPERTY(pickupConfig, HealthPickup, collected);
}
// CANIS EDITOR EXPORTS END HealthPickup
namespace
{
ScriptConf pickupConfig;
}

void HealthPickup::TryCollect(Player &_player, Block &_block)
{
    if (_block.kind != 5 || !_block.pickupAvailable || _player.health >= 100)
        return;

    const Vec3 pickup{_block.x - .023f, _block.y + .1035f, _block.z + .025f};
    Vec3 closest = _player.position;
    closest.y = Clamp(pickup.y, _player.position.y + .5f, _player.position.y + 1.5f);
    if (Length(closest - pickup) < 1.3f)
    {
        _player.health = Min(100.f, _player.health + 40);
        _block.pickupAvailable = false;
    }
}

void HealthPickup::OnNetworkSpawn()
{
    m_spawnPosition = entity.GetComponent<Transform>().position;
}

void HealthPickup::ApplyAvailability(bool _available)
{
    if (available.Value() == _available)
        return;
    const ScriptHandle<HealthPickup> self(this);
    available.Apply(_available);
    if (auto *pickup = self.TryGet(); pickup && !_available)
        pickup->collected.Emit();
}

void HealthPickup::Update(float _deltaTime)
{
    m_age += _deltaTime;
    auto &transform = entity.GetComponent<Transform>();
    transform.position = m_spawnPosition + Vector3{0, Sin(m_age * 2.f) * bobHeight, 0};
    transform.rotation = AngleAxis(m_age * spinSpeed, {0, 1, 0});
}

void RegisterHealthPickupScript(App &_app)
{
    Canis::EditorExports<HealthPickup>::Register(pickupConfig);
    DEFAULT_CONFIG(pickupConfig, HealthPickup);
    pickupConfig.DEFAULT_DRAW_INSPECTOR(HealthPickup);
    _app.RegisterScript(pickupConfig);
}

DEFAULT_UNREGISTER_SCRIPT(pickupConfig, HealthPickup)
