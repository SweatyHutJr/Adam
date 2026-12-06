#include "hooks.h"
#include <Windows.h>
#include <MinHook.h>
#include "../Features/Thirdperson/Thirdperson.h"
#include "../Features/AntiAim/AntiAim.h"

namespace Hooks {

    bool Initialize() {
        if (MH_Initialize() != MH_OK) {
            OutputDebugStringA("[Hooks] MH_Initialize failed\n");
            return false;
        }

        if (!Thirdperson::Install())
            OutputDebugStringA("[Hooks] Thirdperson install failed\n");
        else
            OutputDebugStringA("[Hooks] Thirdperson installed\n");

        if (!AntiAim::Install())
            OutputDebugStringA("[Hooks] AntiAim install failed\n");
        else
            OutputDebugStringA("[Hooks] AntiAim installed\n");

        return true;
    }

    void Shutdown() {
        AntiAim::Uninstall();
        Thirdperson::Uninstall();
        MH_Uninitialize();
    }

    bool IsReady() {
        return Thirdperson::IsInstalled() || AntiAim::IsInstalled();
    }
}