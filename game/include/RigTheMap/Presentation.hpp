#pragma once

#include <Canis/App.hpp>
#include <RigTheMap/UI/ConnectionFields.hpp>
#include <RigTheMap/Construction/ConstructionTool.hpp>
#include <RigTheMap/UI/GameHud.hpp>
#include <RigTheMap/MatchDirector.hpp>
#include <RigTheMap/UI/MenuFrame.hpp>
#include <RigTheMap/Player/PlayerController.hpp>
#include <optional>

namespace RigTheMap
{
class Simulation;
class PlayerMotion;

class Presentation
{
  public:
    Presentation(Canis::App &_app, const MatchAssets &_assets)
        : m_app(_app), m_assets(_assets)
    {
    }

    bool Create();
    bool IsReady() const
    {
        return m_camera && m_hudRoot && m_menuRoot;
    }
    void ActivateMenu(std::string_view _row, std::string_view _direction = {});
    ConnectionFields *Fields()
    {
        return m_menuRoot ? m_menuRoot.GetScript<ConnectionFields>() : nullptr;
    }
    const Canis::Entity *FocusedInput() const;
    ConstructionTool *BuildTool()
    {
        return m_rigRoot ? m_rigRoot.GetScript<ConstructionTool>() : nullptr;
    }
    PlayerController *Controller()
    {
        return m_rigRoot ? m_rigRoot.GetScript<PlayerController>() : nullptr;
    }
    void Draw(const Simulation &_match, uint32_t _local, const MenuFrame &_menu, bool _showMenu,
              Canis::Vector2 _look, const std::string &_notice, float _deltaTime, PlayerMotion *_motion, bool _guest, std::optional<Canis::Vector3> _predictedFeet);

  private:
    Canis::App &m_app;
    const MatchAssets &m_assets;
    Canis::Entity m_rigRoot = nullptr, m_hudRoot = nullptr, m_menuRoot = nullptr;
    Canis::Entity m_camera = nullptr;
    int m_previousCountdown = 0;
};
} // namespace RigTheMap
