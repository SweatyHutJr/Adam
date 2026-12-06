#include <Windows.h>
#include <cstdio>
#include <atomic>
#include <iostream>
#include "../Menu/Overlay/Overlay.h"
#include "../Features/Bhop/Bhop.h"
#include "../Hooks/hooks.h"
#include "updater.h"
#include "globals.h"
#include "../Memory/Memory.h"
#include "../Features/Fov/Fov.h"
#include "../Features/Thirdperson/Thirdperson.h"
#include "../Features/Triggerbot/Triggerbot.h"
#include "../Features/Radar/Radar.h"
#include "../Features/Aimbot/Aimbot.h"
#include "../Features/AntiAim/AntiAim.h"

static volatile bool running = true;
static HANDLE g_mutex = nullptr;

DWORD WINAPI MainThread(LPVOID lpParam)
{
    HMODULE hModule = (HMODULE)lpParam;

    AllocConsole();
    FILE* f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);

    OutputDebugStringA("Waiting for client.dll...\n");
    Updater::init();
    while (!Globals::Modules::clientBase) {
        Sleep(500);
        Updater::init();
    }
    OutputDebugStringA("client.dll found!\n");

    OutputDebugStringA("Waiting for local player to spawn..\n");
    uintptr_t localPlayerPawn = 0;
    while (localPlayerPawn == 0) {
        localPlayerPawn = memory::read<uintptr_t>(Globals::Modules::clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
        Sleep(100);
    }
    OutputDebugStringA("Local player has spawned!\n");

    HWND overlay = SetupOverlay();
    if (!overlay) {
        OutputDebugStringA("Overlay setup failed\n");
        if (f) fclose(f);
        FreeConsole();
        if (g_mutex) { ReleaseMutex(g_mutex); CloseHandle(g_mutex); g_mutex = nullptr; }
        FreeLibraryAndExitThread(hModule, 0);
        return 0;
    }
    InitEspState(Globals::Modules::clientBase);
    OutputDebugStringA("Overlay ready (F11 to unload)\n");

    Hooks::Initialize();
    OutputDebugStringA("[Main] Hooks initialized\n");

    while (ShowCursor(FALSE) >= 0) {}
    MSG msg = {};
    while (running && msg.message != WM_QUIT) {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (GetAsyncKeyState(VK_F11) & 1)
            break;

        if (GetAsyncKeyState(VK_F1) & 1) {
            std::cout << "AA enabled : " << AntiAim::Config.enabled << '\n'
                << "AA mode    : " << AntiAim::Config.modeIndex << '\n'
                << "AA lastVa  : " << (void*)AntiAim::g_lastVa << '\n'
                << "AA lastCmd : " << (void*)AntiAim::g_lastCmd << '\n';
        }

        OverlayFrame();
        Updater::cache();
        BHop::run();
        Triggerbot::Run();
        Aimbot::Run();
        UpdateThirdPersonToggle();
        fovChanger::fovChanger();
    }

    if (f) fclose(f);
    FreeConsole();
    Hooks::Shutdown();
    while (ShowCursor(TRUE) < 0) {}
    TeardownOverlay();
    if (g_mutex) { ReleaseMutex(g_mutex); CloseHandle(g_mutex); g_mutex = nullptr; }
    FreeLibraryAndExitThread(hModule, 0);
    return 0; 
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_mutex = CreateMutexA(nullptr, TRUE, "Cs2CheatInstance_v1");
        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            OutputDebugStringA("[DllMain] already loaded, aborting\n");
            if (g_mutex) { CloseHandle(g_mutex); g_mutex = nullptr; }
            return FALSE;
        }
        DisableThreadLibraryCalls(hModule);
        HANDLE t = CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)MainThread, hModule, 0, nullptr);
        if (t) CloseHandle(t);
    }
    else if (reason == DLL_PROCESS_DETACH) {
        running = false;
    }
    return TRUE;
}