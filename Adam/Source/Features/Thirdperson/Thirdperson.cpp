#include "thirdperson.h"
#include "../../Core/globals.h" 
#include "../../Memory/Memory.h" 

#include <Windows.h>
#include <MinHook.h>
#include <cmath>

namespace {

    constexpr const char* OVERRIDEVIEW_PATTERN = "40 53 57 48 83 EC ? 48 8B FA E8";
    using OverrideViewFn = void(__fastcall*)(__int64, __int64);

    OverrideViewFn oOverrideView = nullptr;
    uintptr_t      overrideViewAddr = 0;

    void __fastcall OverrideViewHook(__int64 a1, __int64 a2) {
        if (oOverrideView)
            oOverrideView(a1, a2);

        if (!a2)
            return;


        if (!Globals::LocalPlayerPawn::localPlayer)  
            return;

        if (Globals::LocalPlayerPawn::lifeState != 0)
            return;

        if (Globals::LocalPlayerPawn::isScoped == 1)     
            return;

        if (Thirdperson::Config.enabled && Thirdperson::Config.thirdpersonToggled) {

            auto* setup = reinterpret_cast<Thirdperson::CViewSetup*>(a2);

            constexpr float DEG2RAD = 3.14159265f / 180.0f;

            const float pitch = setup->angles.x * DEG2RAD;
            const float yaw = setup->angles.y * DEG2RAD;
            const float dist = Thirdperson::Config.distance;

            setup->origin.x -= std::cos(yaw) * std::cos(pitch) * dist;
            setup->origin.y -= std::sin(yaw) * std::cos(pitch) * dist;
            setup->origin.z += std::sin(pitch) * dist * 0.5f;
            setup->origin.z += 30.f;
        }
    }

} 


namespace Thirdperson {

    bool Install() {
        if (overrideViewAddr)
            return true;   

        overrideViewAddr = memory::ScanSig("client.dll", OVERRIDEVIEW_PATTERN);
        if (!overrideViewAddr) {
            OutputDebugStringA("[Thirdperson] OverrideView pattern not found\n");
            return false;
        }

        if (MH_CreateHook(reinterpret_cast<void*>(overrideViewAddr),
            reinterpret_cast<void*>(&OverrideViewHook),
            reinterpret_cast<void**>(&oOverrideView)) != MH_OK) {
            OutputDebugStringA("[Thirdperson] MH_CreateHook failed\n");
            overrideViewAddr = 0;
            return false;
        }

        if (MH_EnableHook(reinterpret_cast<void*>(overrideViewAddr)) != MH_OK) {
            OutputDebugStringA("[Thirdperson] MH_EnableHook failed\n");
            MH_RemoveHook(reinterpret_cast<void*>(overrideViewAddr));
            overrideViewAddr = 0;
            oOverrideView = nullptr;
            return false;
        }

        return true;
    }

    void Uninstall() {
        if (!overrideViewAddr)
            return;
        MH_DisableHook(reinterpret_cast<void*>(overrideViewAddr));
        MH_RemoveHook(reinterpret_cast<void*>(overrideViewAddr));
        overrideViewAddr = 0;
        oOverrideView = nullptr;
    }

    bool IsInstalled() {
        return overrideViewAddr != 0 && oOverrideView != nullptr;
    }

}