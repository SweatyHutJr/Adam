#pragma once
#include <Windows.h>
#include "ImGUI/imgui.h"

namespace Menu {
    struct config {
        bool showMenu = false;
        bool teamCheck = true;
        bool showBox = true;
        bool showHealth = true;
        bool showNames = true;
        bool showDistance = false;
        bool showBones = false;
    };
    inline config Config;

    void drawMenu();
}