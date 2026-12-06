#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <array>
#include <vector>
#include <unordered_map>
#include <iostream>

#include "../ImGUI/imgui.h"
#include "../ImGUI/backends/imgui_impl_win32.h"
#include "../ImGui/backends/imgui_impl_dx11.h"

#include "../../Math/Types.h"
#include "../WorldToScreen.h"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dcomp.lib")

inline ID3D11Device* pd3dDevice = nullptr;
inline ID3D11DeviceContext* pd3dDeviceContext = nullptr;
inline IDXGISwapChain* swapChain = nullptr;
inline ID3D11RenderTargetView* mainRenderTargetView = nullptr;
inline HWND                    hwndOverlay = nullptr;

inline IDCompositionDevice* dcompDevice = nullptr;
inline IDCompositionTarget* dcompTarget = nullptr;
inline IDCompositionVisual* dcompVisual = nullptr;

inline uintptr_t clientBase = 0;
inline uintptr_t entityList = 0;
inline uintptr_t viewMatrixPtr = 0;

inline std::unordered_map<uintptr_t, uintptr_t>  boneArrayCache;
inline std::unordered_map<uintptr_t, PlayerMeta> metaCache;
inline std::vector<uintptr_t>                    cachedControllers;
inline std::vector<uintptr_t>                    cachedPawns;
inline ULONGLONG                                 lastCacheTime = 0;

void InitEspState(uintptr_t base);
void RefreshPlayerCache(uintptr_t localPawn);
void DrawESP(IDXGISwapChain* sc);

bool CreateOverlayDevice(HWND hwnd, int w, int h);
HWND SetupOverlay();
void OverlayFrame();
void TeardownOverlay();

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK OverlayWndProc(HWND, UINT, WPARAM, LPARAM);