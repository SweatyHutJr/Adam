#pragma once
#include <Windows.h>
#include <cstdint>
#include "../../Math/Types.h"   

namespace Thirdperson {

    struct CViewSetup {
        char   pad_0000[0x498];
        float  fov;              // 0x498
        float  fovViewmodel;     // 0x49C
        Vector origin;           // 0x4A0
        char   pad_4AC[0xC];
        QAngle angles;           // 0x4B8
    };

    struct config {
        bool  enabled = false;
        bool thirdpersonToggled = true;
        float distance = 200.f;
    }; inline config Config;

    bool Install();
    void Uninstall();
    bool IsInstalled();

} 



inline const char* keyName[] = {
    "Right Mouse Button",
    "Left Mouse Button",
    "Side Mouse Button 1",
    "Side Mouse Button 2",
    "F3",
};

inline const int keyCodesThirdPerson[] = {
    VK_RBUTTON,
    VK_LBUTTON,
    VK_XBUTTON1,
    VK_XBUTTON2,
    VK_F3,
};

inline int selectedKeyIndexThirdPerson = 0;
inline int activeVkThirdPerson = keyCodesThirdPerson[0];

inline bool isThirdPersonKeyPressed() {
    for (int key : keyCodesThirdPerson)
    {
        if (GetAsyncKeyState(key) & 1)
            return true;
    }
    return false;
}


inline void UpdateThirdPersonToggle() {
    if (GetAsyncKeyState(activeVkThirdPerson) & 1)
    {
        Thirdperson::Config.thirdpersonToggled = !Thirdperson::Config.thirdpersonToggled;  
    }
}