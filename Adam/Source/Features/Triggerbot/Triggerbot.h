#pragma once
#include <Windows.h>

namespace Triggerbot {

    struct config {
        bool enabled = false;
        bool teamCheck = true;
        bool isTriggering = false;
        int  delay = 0;      
    }; inline config Config;

    void Run();
}