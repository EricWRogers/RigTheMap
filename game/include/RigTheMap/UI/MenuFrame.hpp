#pragma once

#include <string>
#include <vector>

namespace RigTheMap
{
enum class MenuScreen
{
    MainMenu, Multiplayer, Connect, Lobby, Pause, Results, Settings, LevelSelect, Gameplay
};

inline constexpr const char *weaponRows[] = {"Rifle", "Shark Launcher", "Hammer", "Shotgun"};

struct MenuOption
{
    std::string row;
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
    std::string focusedRow;
    int connectionMode = 0;
    bool joining = false;
    bool hosting = false;
    bool practice = false;
};
} // namespace RigTheMap
