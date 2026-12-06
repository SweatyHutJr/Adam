// AntiAim.cpp
#include "AntiAim.h"
#include "../../Core/globals.h"
#include "../../Memory/Memory.h"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"
#include <Windows.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <MinHook.h>
#include <algorithm>

#define AA_LOG(...) do { char _b[768]; sprintf_s(_b, __VA_ARGS__); OutputDebugStringA(_b); } while(0)

namespace {

    // ── Patterns from your dump ──
    constexpr const char* PAT_VALIDATEINPUT = "40 53 48 83 EC ? 48 8B D9 E8 ? ? ? ? 33 C0 C6 83 ? ? ? ? 00 48 C7 83";
    constexpr const char* PAT_CREATEMOVE = "48 8B C4 4C 89 40 ? 48 89 48 ? 55 53 57";
    constexpr const char* PAT_GETVIEWANGLES = "4C 8B C1 85 D2 74 ? 48 8D 05";
    constexpr const char* PAT_SETVIEWANGLES = "85 D2 75 ? 48 63 81";

    constexpr uintptr_t OFF_LOCALPLAYERPAWN = 0x255EAB8;

    // ── CBaseUserCmdPB layout ──
    namespace layout {
        constexpr uintptr_t CMD_TO_BASECMD = 0x40;
        constexpr uintptr_t BASECMD_HAS_BITS = 0x10;
        constexpr uintptr_t BASECMD_TO_VIEWANGLE = 0x40;
        constexpr uintptr_t BASECMD_FORWARDMOVE = 0x58;
        constexpr uintptr_t BASECMD_LEFTMOVE = 0x5C;
        constexpr uintptr_t BASECMD_MOUSEDX = 0x70;
        constexpr uintptr_t BASECMD_MOUSEDY = 0x74;

        constexpr uint32_t BITS_VIEWANGLES = 0x0004;
        constexpr uint32_t BITS_FORWARDMOVE = 0x0040;
        constexpr uint32_t BITS_LEFTMOVE = 0x0080;
        constexpr uint32_t BITS_MOUSEDX = 0x1000;
        constexpr uint32_t BITS_MOUSEDY = 0x2000;

        constexpr uint32_t QA_X = 0x1;
        constexpr uint32_t QA_Y = 0x2;
        constexpr uint32_t QA_Z = 0x4;
    }

    typedef QAngle* (__fastcall* GetViewAnglesFn)(void*, int);
    typedef void(__fastcall* SetViewAnglesFn)(void*, int, QAngle*);

    GetViewAnglesFn g_GetViewAngles = nullptr;
    SetViewAnglesFn g_SetViewAngles = nullptr;
    void* g_origVI = nullptr;
    void* g_origCM = nullptr;

    int g_viCalls = 0;
    int g_cmCalls = 0;

    static uintptr_t ScanPattern(HMODULE hMod, const char* pattern) {
        if (!hMod) return 0;
        auto dos = (IMAGE_DOS_HEADER*)hMod;
        auto nt = (IMAGE_NT_HEADERS*)((uint8_t*)hMod + dos->e_lfanew);
        uint8_t* base = (uint8_t*)hMod;
        size_t   size = nt->OptionalHeader.SizeOfImage;

        uint8_t bytes[256]; bool wild[256]; int len = 0;
        for (const char* p = pattern; *p && len < 255; ) {
            while (*p == ' ') p++;
            if (!*p) break;
            if (*p == '?') {
                wild[len] = true; bytes[len] = 0; len++;
                p++; if (*p == '?') p++;
            }
            else {
                wild[len] = false;
                char hex[3] = { p[0], p[1], 0 };
                bytes[len] = (uint8_t)strtoul(hex, nullptr, 16);
                len++; p += 2;
            }
        }
        for (size_t i = 0; i + len <= size; i++) {
            bool ok = true;
            for (int j = 0; j < len; j++)
                if (!wild[j] && base[i + j] != bytes[j]) { ok = false; break; }
            if (ok) return (uintptr_t)(base + i);
        }
        return 0;
    }

    static float ReadPawnSensitivity() {
        __try {
            HMODULE client = GetModuleHandleA("client.dll");
            if (!client) return 0.0f;
            void* pawn = *(void**)((uintptr_t)client + OFF_LOCALPLAYERPAWN);
            if (!pawn) return 0.0f;
            float baseSens = *(float*)((uintptr_t)pawn + 0x14A0);
            float fovAdj = *(float*)((uintptr_t)pawn + 0x149C);
            if (baseSens < 0.01f || baseSens > 100.0f) return 0.0f;
            if (fovAdj < 0.01f || fovAdj   > 10.0f)  fovAdj = 1.0f;
            return baseSens * fovAdj;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 0.0f; }
    }

    __int64 __fastcall HookedValidateInput(void* CSGOInput, int a2) {
        g_viCalls++;
        if (g_viCalls == 1) AA_LOG("[AA] ValidateInput fired\n");

        typedef __int64(__fastcall* Fn)(void*, int);
        Fn orig = (Fn)g_origVI;

        if (!AntiAim::Config.enabled || !g_GetViewAngles || !g_SetViewAngles)
            return orig ? orig(CSGOInput, a2) : 0;

        QAngle saved = {}; bool have = false;
        __try {
            QAngle* p = g_GetViewAngles(CSGOInput, 0);
            if (p) { saved = *p; have = true; }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}

        __int64 ret = orig ? orig(CSGOInput, a2) : 0;

        if (have) {
            __try { g_SetViewAngles(CSGOInput, 0, &saved); }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        return ret;
    }

    double __fastcall HookedCreateMove(void* CSGOInput, unsigned int Slot, void* Command) {
        g_cmCalls++;

        typedef double(__fastcall* Fn)(void*, unsigned int, void*);
        Fn orig = (Fn)g_origCM;

        double ret = orig ? orig(CSGOInput, Slot, Command) : 0.0;

        if (!AntiAim::Config.enabled || !Command) {
            AntiAim::haveLastFake = false;
            return ret;
        }

        __try {
            void* baseRaw = *(void**)((uintptr_t)Command + layout::CMD_TO_BASECMD);
            if (!baseRaw) return ret;
            CMsgQAngle* va = *(CMsgQAngle**)((uintptr_t)baseRaw + layout::BASECMD_TO_VIEWANGLE);
            if (!va) return ret;

            int32_t* pMdx = (int32_t*)((uintptr_t)baseRaw + layout::BASECMD_MOUSEDX);
            int32_t* pMdy = (int32_t*)((uintptr_t)baseRaw + layout::BASECMD_MOUSEDY);

            AntiAim::ApplyFakeAngles(baseRaw, va, pMdx, pMdy, va->x, va->y, *pMdx);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return ret;
    }
}

void AntiAim::ApplyFakeAngles(void* baseRaw, CMsgQAngle* va, int32_t* pMdx, int32_t* pMdy,
    float realPitch, float realYaw, int32_t gameMdx)
{
    // ── 1. Calibrate scale from observed real mouse movement ──
    if (gameMdx != 0 && haveLastFake) {
        float dReal = realYaw - lastRealYaw;
        while (dReal > 180.0f)  dReal -= 360.0f;
        while (dReal < -180.0f) dReal += 360.0f;
        if (std::fabsf(dReal) > 0.01f) {
            float observed = std::fabsf(dReal / (float)gameMdx);
            if (observed > 0.0001f && observed < 0.5f)
                cachedScale = observed;
        }
    }
    float pawnSens = ReadPawnSensitivity();
    if (pawnSens > 0.001f) cachedScale = pawnSens * 0.022f;

    lastRealYaw = realYaw;

    // ── 2. Compute target fake angles (TurnAround only) ──
    float fakePitch = std::clamp(Config.pitch, -89.0f, 89.0f);
    float fakeYaw = realYaw + Config.yawOffset;
    while (fakeYaw > 180.0f)  fakeYaw -= 360.0f;
    while (fakeYaw < -180.0f) fakeYaw += 360.0f;

    // ── 3. Prime on first tick ──
    if (!haveLastFake) {
        lastFakePitch = realPitch;
        lastFakeYaw = realYaw;
        haveLastFake = true;
    }

    // ── 4. Compute delta from last sent fake to this fake ──
    float dYaw = fakeYaw - lastFakeYaw;
    while (dYaw > 180.0f)  dYaw -= 360.0f;
    while (dYaw < -180.0f) dYaw += 360.0f;
    float dPitch = fakePitch - lastFakePitch;

    // ── 5. mdx/mdy that would produce this delta ──
    int32_t newMdx = (int32_t)(dYaw / cachedScale);
    int32_t newMdy = (int32_t)(dPitch / cachedScale);
    if (newMdx > 32000) newMdx = 32000;
    if (newMdx < -32000) newMdx = -32000;
    if (newMdy > 32000) newMdy = 32000;
    if (newMdy < -32000) newMdy = -32000;

    // ── 6. Write to cmd ──
    va->x = fakePitch;
    va->y = fakeYaw;
    va->z = 0.0f;
    va->has_bits |= (layout::QA_X | layout::QA_Y | layout::QA_Z);

    *pMdx = newMdx;
    *pMdy = newMdy;

    uint32_t* hasBits = (uint32_t*)((uintptr_t)baseRaw + layout::BASECMD_HAS_BITS);
    *hasBits |= layout::BITS_VIEWANGLES | layout::BITS_MOUSEDX | layout::BITS_MOUSEDY;

    // ── 7. Movement fix ──
    if (Config.moveFix) {
        float* pForward = (float*)((uintptr_t)baseRaw + layout::BASECMD_FORWARDMOVE);
        float* pLeft = (float*)((uintptr_t)baseRaw + layout::BASECMD_LEFTMOVE);

        float fm = *pForward;
        float sm = *pLeft;

        if (std::fabsf(fm) > 0.01f || std::fabsf(sm) > 0.01f) {
            const float dRad = (realYaw - fakeYaw) * (3.14159265f / 180.0f);
            const float cD = cosf(dRad);
            const float sD = sinf(dRad);

            *pForward = fm * cD - sm * sD;
            *pLeft = fm * sD + sm * cD;

            *hasBits |= (layout::BITS_FORWARDMOVE | layout::BITS_LEFTMOVE);
        }
    }

    // ── 8. Update tracking ──
    lastFakePitch = fakePitch;
    lastFakeYaw = fakeYaw;

    // ── 9. Log ──
    static int t = 0;
    if (++t % 200 == 0) {
        AA_LOG("[AA] TurnAround real=%.1f/%.1f fake=%.1f/%.1f dY=%.1f dP=%.1f mdx=%d mdy=%d scale=%.5f\n",
            realPitch, realYaw, fakePitch, fakeYaw,
            dYaw, dPitch, newMdx, newMdy, cachedScale);
    }
}

bool AntiAim::Install() {
    HMODULE client = GetModuleHandleA("client.dll");
    if (!client) { AA_LOG("[AA] client.dll not loaded\n"); return false; }

    uintptr_t vaAddr = ScanPattern(client, PAT_VALIDATEINPUT);
    uintptr_t cmAddr = ScanPattern(client, PAT_CREATEMOVE);
    uintptr_t getVA = ScanPattern(client, PAT_GETVIEWANGLES);
    uintptr_t setVA = ScanPattern(client, PAT_SETVIEWANGLES);

    if (!vaAddr || !cmAddr || !getVA || !setVA) return false;

    g_GetViewAngles = (GetViewAnglesFn)getVA;
    g_SetViewAngles = (SetViewAnglesFn)setVA;

    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) return false;

    if (MH_CreateHook((LPVOID)vaAddr, (LPVOID)&HookedValidateInput,
        (LPVOID*)&g_origVI) != MH_OK) return false;
    if (MH_CreateHook((LPVOID)cmAddr, (LPVOID)&HookedCreateMove,
        (LPVOID*)&g_origCM) != MH_OK) return false;
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) return false;

    return true;
}

void AntiAim::Uninstall() {
    if (g_origVI || g_origCM) {
        MH_DisableHook(MH_ALL_HOOKS);
        MH_RemoveHook(MH_ALL_HOOKS);
        g_origVI = nullptr;
        g_origCM = nullptr;
    }
    g_GetViewAngles = nullptr;
    g_SetViewAngles = nullptr;
}

bool AntiAim::IsInstalled() {
    return g_origVI != nullptr && g_origCM != nullptr;
}