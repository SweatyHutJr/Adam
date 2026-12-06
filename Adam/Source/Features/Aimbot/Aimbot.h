#pragma once
#include <Windows.h>

namespace Aimbot {
    struct Config_t {
        bool  enabled = false;
        bool  targetTeammates = false;
        bool  visibleOnly = false;
        bool  showFovCircle = true;
        float fov = 10.0f;
        float smooth = 1.0f;
    }; inline Config_t Config;

    inline const char* aimKeyNames[] = {
        "Right Mouse Button",
        "Left Mouse Button",
        "Side Mouse Button 1",
        "Side Mouse Button 2",
        "Shift",
    };
    inline const int aimKeyCodes[] = {
        VK_RBUTTON,
        VK_LBUTTON,
        VK_XBUTTON1,
        VK_XBUTTON2,
        VK_SHIFT,
    };
    inline int selectedAimKeyIndex = 2;

    void Run();
    void Draw();
}