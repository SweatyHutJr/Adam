#include "AntiAim.h"
#include "../../Core/globals.h"
#include "../../Memory/Memory.h"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"
#include <Windows.h>
#include <cmath>
#include <cstdlib>
#include <MinHook.h>
#include <algorithm>

namespace {

    constexpr const char* patternValidateInput = "40 53 48 83 EC ? 48 8B D9 E8 ? ? ? ? 33 C0 C6 83 ? ? ? ? 00 48 C7 83";
    constexpr const char* patternCreateMove = "48 8B C4 4C 89 40 ? 48 89 48 ? 55 53 57";
    constexpr const char* patternGetViewAngles = "4C 8B C1 85 D2 74 ? 48 8D 05";
    constexpr const char* patternSetViewAngles = "85 D2 75 ? 48 63 81";

    constexpr uintptr_t offsetLocalPlayerPawn = 0x255EAB8;

    namespace offsets {
        constexpr uintptr_t toBaseCmd = 0x40;
        constexpr uintptr_t hasBits = 0x10;
        constexpr uintptr_t toViewAngles = 0x40;
        constexpr uintptr_t forwardMove = 0x58;
        constexpr uintptr_t leftMove = 0x5C;
        constexpr uintptr_t mouseDx = 0x70;
        constexpr uintptr_t mouseDy = 0x74;

        constexpr uint32_t viewAnglesBit = 0x0004;
        constexpr uint32_t forwardMoveBit = 0x0040;
        constexpr uint32_t leftMoveBit = 0x0080;
        constexpr uint32_t mouseDxBit = 0x1000;
        constexpr uint32_t mouseDyBit = 0x2000;

        constexpr uint32_t angleXBit = 0x1;
        constexpr uint32_t angleYBit = 0x2;
        constexpr uint32_t angleZBit = 0x4;
    }

    typedef QAngle* (__fastcall* GetViewAnglesFn)(void*, int);
    typedef void(__fastcall* SetViewAnglesFn)(void*, int, QAngle*);

    GetViewAnglesFn getViewAngles = nullptr;
    SetViewAnglesFn setViewAngles = nullptr;
    void* origValidateInput = nullptr;
    void* origCreateMove = nullptr;

    static float readPawnSensitivity() {
        __try {
            HMODULE client = GetModuleHandleA("client.dll");
            if (!client) return 0.0f;
            void* pawn = *(void**)((uintptr_t)client + offsetLocalPlayerPawn);
            if (!pawn) return 0.0f;
            float baseSens = *(float*)((uintptr_t)pawn + 0x14A0);
            float fovAdj = *(float*)((uintptr_t)pawn + 0x149C);
            if (baseSens < 0.01f || baseSens > 100.0f) return 0.0f;
            if (fovAdj < 0.01f || fovAdj   > 10.0f)  fovAdj = 1.0f;
            return baseSens * fovAdj;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { return 0.0f; }
    }

    __int64 __fastcall hookedValidateInput(void* csgoInput, int a2) {
        typedef __int64(__fastcall* Fn)(void*, int);
        Fn orig = (Fn)origValidateInput;

        if (!AntiAim::Config.enabled || !getViewAngles || !setViewAngles)
            return orig ? orig(csgoInput, a2) : 0;

        QAngle saved = {}; bool have = false;
        __try {
            QAngle* p = getViewAngles(csgoInput, 0);
            if (p) { saved = *p; have = true; }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}

        __int64 ret = orig ? orig(csgoInput, a2) : 0;

        if (have) {
            __try { setViewAngles(csgoInput, 0, &saved); }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        return ret;
    }

    double __fastcall hookedCreateMove(void* csgoInput, unsigned int slot, void* command) {
        typedef double(__fastcall* Fn)(void*, unsigned int, void*);
        Fn orig = (Fn)origCreateMove;

        double ret = orig ? orig(csgoInput, slot, command) : 0.0;

        if (!AntiAim::Config.enabled || !command) {
            AntiAim::haveLastFake = false;
            return ret;
        }

        __try {
            void* baseCmd = *(void**)((uintptr_t)command + offsets::toBaseCmd);
            if (!baseCmd) return ret;
            CMsgQAngle* va = *(CMsgQAngle**)((uintptr_t)baseCmd + offsets::toViewAngles);
            if (!va) return ret;

            int32_t* pMdx = (int32_t*)((uintptr_t)baseCmd + offsets::mouseDx);
            int32_t* pMdy = (int32_t*)((uintptr_t)baseCmd + offsets::mouseDy);

            AntiAim::ApplyFakeAngles(baseCmd, va, pMdx, pMdy, va->x, va->y, *pMdx);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return ret;
    }
}

void AntiAim::ApplyFakeAngles(void* baseCmd, CMsgQAngle* va, int32_t* pMdx, int32_t* pMdy,
    float realPitch, float realYaw, int32_t gameMdx)
{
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

    float pawnSens = readPawnSensitivity();
    if (pawnSens > 0.001f) cachedScale = pawnSens * 0.022f;

    lastRealYaw = realYaw;

    float fakePitch = std::clamp(Config.pitch, -89.0f, 89.0f);
    float fakeYaw = realYaw + Config.yawOffset;
    while (fakeYaw > 180.0f)  fakeYaw -= 360.0f;
    while (fakeYaw < -180.0f) fakeYaw += 360.0f;

    if (!haveLastFake) {
        lastFakePitch = realPitch;
        lastFakeYaw = realYaw;
        haveLastFake = true;
    }

    float dYaw = fakeYaw - lastFakeYaw;
    while (dYaw > 180.0f)  dYaw -= 360.0f;
    while (dYaw < -180.0f) dYaw += 360.0f;
    float dPitch = fakePitch - lastFakePitch;

    int32_t newMdx = (int32_t)(dYaw / cachedScale);
    int32_t newMdy = (int32_t)(dPitch / cachedScale);

    if (newMdx > 32000) newMdx = 32000;
    if (newMdx < -32000) newMdx = -32000;
    if (newMdy > 32000) newMdy = 32000;
    if (newMdy < -32000) newMdy = -32000;

    va->x = fakePitch;
    va->y = fakeYaw;
    va->z = 0.0f;
    va->has_bits |= (offsets::angleXBit | offsets::angleYBit | offsets::angleZBit);

    *pMdx = newMdx;
    *pMdy = newMdy;

    uint32_t* hasBits = (uint32_t*)((uintptr_t)baseCmd + offsets::hasBits);
    *hasBits |= offsets::viewAnglesBit | offsets::mouseDxBit | offsets::mouseDyBit;

    if (Config.moveFix) {
        float* pForward = (float*)((uintptr_t)baseCmd + offsets::forwardMove);
        float* pLeft = (float*)((uintptr_t)baseCmd + offsets::leftMove);

        float fm = *pForward;
        float sm = *pLeft;

        if (std::fabsf(fm) > 0.01f || std::fabsf(sm) > 0.01f) {
            const float dRad = (realYaw - fakeYaw) * (3.14159265f / 180.0f);
            const float cD = cosf(dRad);
            const float sD = sinf(dRad);

            *pForward = fm * cD - sm * sD;
            *pLeft = fm * sD + sm * cD;

            *hasBits |= (offsets::forwardMoveBit | offsets::leftMoveBit);
        }
    }

    lastFakePitch = fakePitch;
    lastFakeYaw = fakeYaw;
}

bool AntiAim::Install() {
    uintptr_t vaAddr = memory::ScanSig("client.dll", patternValidateInput);
    uintptr_t cmAddr = memory::ScanSig("client.dll", patternCreateMove);
    uintptr_t getVA = memory::ScanSig("client.dll", patternGetViewAngles);
    uintptr_t setVA = memory::ScanSig("client.dll", patternSetViewAngles);

    if (!vaAddr || !cmAddr || !getVA || !setVA) 
        return false;

    getViewAngles = (GetViewAnglesFn)getVA;
    setViewAngles = (SetViewAnglesFn)setVA;

    MH_STATUS st = MH_Initialize();
    if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) 
        return false;

    if (MH_CreateHook((LPVOID)vaAddr, (LPVOID)&hookedValidateInput,
        (LPVOID*)&origValidateInput) != MH_OK) 
        return false;

    if (MH_CreateHook((LPVOID)cmAddr, (LPVOID)&hookedCreateMove,
        (LPVOID*)&origCreateMove) != MH_OK) 
        return false;

    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) 
        return false;

    return true;
}

void AntiAim::Uninstall() {
    if (origValidateInput || origCreateMove) {
        MH_DisableHook(MH_ALL_HOOKS);
        MH_RemoveHook(MH_ALL_HOOKS);
        origValidateInput = nullptr;
        origCreateMove = nullptr;
    }
    getViewAngles = nullptr;
    setViewAngles = nullptr;
}

bool AntiAim::IsInstalled() {
    return origValidateInput != nullptr && origCreateMove != nullptr;
}