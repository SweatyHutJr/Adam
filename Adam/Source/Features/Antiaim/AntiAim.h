#pragma once
#include <Windows.h>
#include <cstdint>
#include "../../Memory/structs.h"

namespace AntiAim {

    enum class Mode { TurnAround = 0 };

    struct Config_t {
        bool  enabled = false;
        bool  moveFix = true;
        int   modeIndex = 0;

        float pitch = 89.0f;
        float yawOffset = 180.0f;
    }; inline Config_t Config;

    inline const char* modeNames[] = { "Turn Around" };

    inline float cachedScale = 0.022f;
    inline float lastRealYaw = 0.0f;
    inline float lastFakeYaw = 0.0f;
    inline float lastFakePitch = 0.0f;
    inline bool  haveLastFake = false;
    inline int   lastModeIndex = -1;

    inline CBaseUserCmdPB* lastCmd = nullptr;
    inline CSGOUserCmdPB* lastUserCmd = nullptr;
    inline CMsgQAngle* lastVa = nullptr;

    void ApplyFakeAngles(void* baseCmd, CMsgQAngle* va, int32_t* pMdx, int32_t* pMdy,
        float realPitch, float realYaw, int32_t gameMdx);

    bool Install();
    void Uninstall();
    bool IsInstalled();
}