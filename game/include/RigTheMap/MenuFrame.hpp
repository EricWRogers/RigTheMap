#pragma once

#include <string>
#include <vector>

namespace RigTheMap
{
enum class MenuScreen
{
    MainMenu, Multiplayer, Connect, Lobby, Pause, Results, Settings, LevelSelect, Gameplay
};

inline constexpr int primaryWeaponToggleAction = 52;

struct MenuOption
{
    int action;
    std::string label;
    bool enabled = true;
    float volume = -1.f;
};

struct MenuFrame
{
    MenuScreen screen;
    std::string title;
    std::string status;
    std::string detail;
    std::vector<MenuOption> options;
    int focusedAction = -1;
};

struct MenuSelection
{
    int action = -1;
    float volume = -1.f;
};
} // namespace RigTheMap
