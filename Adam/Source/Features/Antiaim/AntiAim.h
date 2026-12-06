#pragma once
#include <Windows.h>
#include <cstdint>
#include "../../Memory/structs.h"

namespace AntiAim {

    // Spin removed. Only TurnAround remains.
    enum class Mode { TurnAround = 0 };

    struct Config_t {
        bool  enabled = false;
        bool  moveFix = true;
        int   modeIndex = 0; // kept for compatibility, unused now

        // ── TurnAround settings ──
        float pitch = 89.0f;
        float yawOffset = 180.0f;
    }; inline Config_t Config;

    inline const char* modeNames[] = { "Turn Around" };

    // ── Shared state ──
    inline float cachedScale = 0.022f;
    inline float lastRealYaw = 0.0f;
    inline float lastFakeYaw = 0.0f;
    inline float lastFakePitch = 0.0f;
    inline bool  haveLastFake = false;
    inline int   lastModeIndex = -1;

    // ── Deprecated pointers (kept to prevent compile errors elsewhere) ──
    inline CBaseUserCmdPB* g_lastCmd = nullptr;
    inline CSGOUserCmdPB* g_lastUserCmd = nullptr;
    inline CMsgQAngle* g_lastVa = nullptr;

    void ApplyFakeAngles(void* baseRaw, CMsgQAngle* va, int32_t* pMdx, int32_t* pMdy,
        float realPitch, float realYaw, int32_t gameMdx);

    bool Install();
    void Uninstall();
    bool IsInstalled();
}