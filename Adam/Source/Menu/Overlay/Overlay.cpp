#include "Overlay.h"
#include "../Menu.h"
#include "../ImGUI/imgui_internal.h"
#include "../../Memory/Memory.h"
#include "../../Core/updater.h"
#include "../../Features/Radar/Radar.h"
#include "../../Features/Aimbot/Aimbot.h"

void InitEspState(uintptr_t base) {
    clientBase = base;
    entityList = memory::read<uintptr_t>(base + cs2_dumper::offsets::client_dll::dwEntityList);
    viewMatrixPtr = base + cs2_dumper::offsets::client_dll::dwViewMatrix;
}

void RefreshPlayerCache(uintptr_t localPawn) {

    uintptr_t listEntry = memory::read<uintptr_t>(entityList + 0x10);
    if (!listEntry)
        return;

    if (GetTickCount64() - lastCacheTime <= 3000 && !cachedControllers.empty()) 
        return;

    cachedControllers.clear();
    cachedPawns.clear();

    for (int i = 1; i < 64; i++) {
        uintptr_t pc = memory::read<uintptr_t>(listEntry + i * 0x70);
        if (!pc)
            continue;

        uintptr_t pawnId = memory::read<uintptr_t>(pc + cs2_dumper::schemas::client_dll::CCSPlayerController::m_hPlayerPawn);
        if (!pawnId) 
            continue;
        uintptr_t le2 = memory::read<uintptr_t>(entityList + 0x8 * ((pawnId & 0x7FFF) >> 9) + 0x10);
        if (!le2) 
            continue;

        uintptr_t pawn = memory::read<uintptr_t>(le2 + 0x70 * (pawnId & 0x1FF));
        if (!pawn)
            continue;

        cachedControllers.push_back(pc);
        cachedPawns.push_back(pawn);

        PlayerMeta meta;
        meta.team = memory::read<int>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
        nameBuf nb = memory::read<nameBuf>(pc + cs2_dumper::schemas::client_dll::CBasePlayerController::m_iszPlayerName);
        memcpy(meta.name, nb.data, sizeof(meta.name));
        meta.nameValid = true;
        metaCache[pawn] = meta;
    }

    auto prune = [&](auto& m) {
        for (auto it = m.begin(); it != m.end(); )
            if (std::find(cachedPawns.begin(), cachedPawns.end(), it->first) == cachedPawns.end())
                it = m.erase(it);
            else ++it;
        };
    prune(boneArrayCache);
    prune(metaCache);

    lastCacheTime = GetTickCount64();
}


void DrawESP(IDXGISwapChain* sc) {
    if (!sc || !clientBase)
        return;

    DXGI_SWAP_CHAIN_DESC sd = {};
    sc->GetDesc(&sd);
    const int W = (int)sd.BufferDesc.Width;
    const int H = (int)sd.BufferDesc.Height;
    if (W <= 0 || H <= 0)
        return;

    auto draw_list = ImGui::GetBackgroundDrawList();
    if (!draw_list)
        return;

    uintptr_t localPawn = memory::read<uintptr_t>(clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
    if (!localPawn)
        return;

    std::array<float, 16> viewMatrix{};
    if (!memory::readRaw(viewMatrixPtr, viewMatrix.data(), sizeof(viewMatrix))) 
        return;

    int localHealth = memory::read<int>(localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
    int lTeam = memory::read<int>(localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
    (void)localHealth;

    RefreshPlayerCache(localPawn);

    oldOrigin localPos = memory::read<oldOrigin>(localPawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
    Vector3   viewOffset = memory::read<Vector3>(localPawn + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset);

    Vector3 localEye = {
        localPos.cords[0] + viewOffset.x,
        localPos.cords[1] + viewOffset.y,
        localPos.cords[2] + viewOffset.z
    };

    if (GetAsyncKeyState(VK_F1) & 1) {
        std::cout << "origin.z: " << localPos.cords[2] << std::endl;
        std::cout << "viewOffset.z: " << viewOffset.z << std::endl;
        std::cout << "localEye.z: " << localEye.z << std::endl;
    }

    {
        const auto& pawns = cachedPawns;
        for (size_t p = 0; p < pawns.size(); p++) {
            uintptr_t pawn = pawns[p];
            if (pawn == localPawn)
                continue;

            oldOrigin player = memory::read<oldOrigin>(pawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
            int health = memory::read<int>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);

            int team = 0;
            auto mIt = metaCache.find(pawn);
            if (mIt != metaCache.end()) team = mIt->second.team;

            if (Menu::Config.teamCheck && team == lTeam)
                continue;

            if (!health || health > 100) 
                continue;

            Vector3 feetPos = { player.cords[0], player.cords[1], player.cords[2] };
            Vector3 headPos = { feetPos.x, feetPos.y, feetPos.z + 65.0f };
            Vector2 feet, head;

            float dx = localEye.x - feetPos.x;
            float dy = localEye.y - feetPos.y;
            float dz = localEye.z - feetPos.z;
            float distF = sqrtf(dx * dx + dy * dy + dz * dz);
            if (std::isnan(distF)
                ) continue;

            int distance = (int)(distF * 0.01905f);

            if (!worldToScreen(feetPos, feet, viewMatrix.data(), W, H))
                continue;

            if (!worldToScreen(headPos, head, viewMatrix.data(), W, H)) 
                continue;

            int topY = (int)head.y, bottomY = (int)feet.y;
            if (topY > bottomY) std::swap(topY, bottomY);
            topY -= 5;
            int boxH = bottomY - topY;
            if (boxH < 5) continue;
            int boxW = (int)(boxH / 2.25f);
            int leftX = (int)(head.x - boxW / 2);
            int rightX = (int)(head.x + boxW / 2);

            if (Menu::Config.showBox) {
                draw_list->AddRect(ImVec2((float)leftX, (float)topY),
                    ImVec2((float)rightX, (float)bottomY),
                    IM_COL32(200, 100, 255, 255), 0.0f, 0, 1.5f);
            }

            if (Menu::Config.showHealth) {
                int hbX = leftX - 6;
                for (int i = 0; i < boxH; i++) {
                    float ph = 100.0f - ((float)i / boxH) * 100.0f;
                    if (ph > health) continue;
                    int r, g, b;
                    if (ph > 50) { r = (int)(255 * (100 - ph) / 50.0f); g = 255; }
                    else { r = 255; g = (int)(255 * ph / 50.0f); }
                    b = 0;
                    draw_list->AddLine(ImVec2((float)hbX, (float)(topY + i)),
                        ImVec2((float)(hbX + 3), (float)(topY + i)),
                        IM_COL32(r, g, b, 255), 1.0f);
                }
            }

            if (Menu::Config.showNames) {
                const char* nameStr = "";
                if (mIt != metaCache.end() && mIt->second.nameValid)
                    nameStr = mIt->second.name;
                draw_list->AddText(
                    ImVec2((float)head.x - ImGui::CalcTextSize(nameStr).x / 2, (float)topY - 18),
                    IM_COL32(200, 100, 255, 255), nameStr);
            }

            if (Menu::Config.showDistance) {
                char distStr[32];
                std::snprintf(distStr, sizeof(distStr), "%dm", distance);
                draw_list->AddText(
                    ImVec2((float)head.x - ImGui::CalcTextSize(distStr).x / 2, (float)bottomY + 5),
                    IM_COL32(200, 100, 255, 255), distStr);
            }

            if (!Menu::Config.showBones) 
                continue;

            uintptr_t boneArray = 0;
            auto bit = boneArrayCache.find(pawn);
            if (bit != boneArrayCache.end()) {
                boneArray = bit->second;
            }
            else {
                uintptr_t gsn = memory::read<uintptr_t>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
                if (gsn > 0x10000 && gsn < 0x00007FFFFFFFFFFF) {
                    boneArray = memory::read<uintptr_t>(gsn + 0x1c0);
                    if (boneArray > 0x10000 && boneArray < 0x00007FFFFFFFFFFF)
                        boneArrayCache[pawn] = boneArray;
                }
            }
            if (!boneArray)
                continue;

            static const int bonePairs[][2] = {
                { 7,6 },{ 6,4 },{ 4,3 },{ 3,2 },{ 2,1 },
                { 4,12 },{ 12,13 },{ 13,14 },{ 14,15 },{ 4,8 },
                { 8,9 },{ 9,10 },{ 10,11 },{ 1,20 },{ 20,21 },
                { 21,22 },{ 1,17 },{ 17,18 },{ 18,19 },
            };
            Vector2 sb[23] = {};
            bool    valid[23] = { false };

            if (memory::readBoneArray(boneArray, 22)) {
                for (int i = 1; i <= 22; i++) {
                    Vector3 bp;
                    if (!memory::getBoneFromBuffer(i, bp)) 
                        continue;

                    if (!worldToScreen(bp, sb[i], viewMatrix.data(), W, H)) 
                        continue;

                    if (sb[i].x >= 0 && sb[i].x <= W && sb[i].y >= 0 && sb[i].y <= H)
                        valid[i] = true;
                }
            }
            for (auto& pr : bonePairs)
                if (valid[pr[0]] && valid[pr[1]])
                    draw_list->AddLine(ImVec2(sb[pr[0]].x, sb[pr[0]].y),
                        ImVec2(sb[pr[1]].x, sb[pr[1]].y),
                        IM_COL32(255, 0, 0, 255), 1.5f);
            if (valid[7])
                draw_list->AddCircle(ImVec2(sb[7].x, sb[7].y), 5.0f,
                    IM_COL32(255, 0, 0, 255), 0, 1.5f);
        }
    }
}


LRESULT CALLBACK OverlayWndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l))
        return true;
    return DefWindowProc(h, m, w, l);
}

bool CreateOverlayDevice(HWND hwnd, int w, int h) {
    D3D_FEATURE_LEVEL fl = {};
    D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        featureLevels, ARRAYSIZE(featureLevels), D3D11_SDK_VERSION,
        &pd3dDevice, &fl, &pd3dDeviceContext);
    if (FAILED(hr)) 
        return false;

    IDXGIDevice* dxgiDevice = nullptr;
    hr = pd3dDevice->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);
    if (!dxgiDevice)
        return false;

    IDXGIAdapter* adapter = nullptr;
    dxgiDevice->GetAdapter(&adapter);

    IDXGIFactory2* factory = nullptr;
    adapter->GetParent(__uuidof(IDXGIFactory2), (void**)&factory);
    adapter->Release();
    if (!factory) { 
        dxgiDevice->Release();
        return false; 
    }

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = w;
    desc.Height = h;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    desc.Scaling = DXGI_SCALING_STRETCH;

    IDXGISwapChain1* swapChain1 = nullptr;
    hr = factory->CreateSwapChainForComposition(pd3dDevice, &desc, nullptr, &swapChain1);
    factory->Release();
    if (FAILED(hr)) { dxgiDevice->Release(); return false; }
    swapChain = swapChain1;

    hr = DCompositionCreateDevice(dxgiDevice, __uuidof(IDCompositionDevice), (void**)&dcompDevice);
    dxgiDevice->Release();
    if (FAILED(hr)) 
        return false;

    dcompDevice->CreateTargetForHwnd(hwnd, TRUE, &dcompTarget);
    dcompDevice->CreateVisual(&dcompVisual);
    dcompVisual->SetContent(swapChain);
    dcompTarget->SetRoot(dcompVisual);
    dcompDevice->Commit();

    ID3D11Texture2D* bb = nullptr;
    swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    if (bb) {
        pd3dDevice->CreateRenderTargetView(bb, nullptr, &mainRenderTargetView);
        bb->Release();
    }
    return mainRenderTargetView != nullptr;
}

HWND SetupOverlay() {
    HWND game = nullptr;
    while (!game) {
        EnumWindows([](HWND w, LPARAM lp) -> BOOL {
            DWORD pid = 0; GetWindowThreadProcessId(w, &pid);
            if (pid != GetCurrentProcessId())     
                return TRUE;

            if (!IsWindowVisible(w))               
                return TRUE;

            RECT r; GetClientRect(w, &r);
            if (r.right <= 100 || r.bottom <= 100)
                return TRUE;

            char cls[256]; GetClassNameA(w, cls, 256);
            if (strcmp(cls, "ConsoleWindowClass") == 0)
                return TRUE;

            *(HWND*)lp = w;
            return FALSE;
            }, (LPARAM)&game);

        if (!game) 
            Sleep(500);
    }

    RECT cr; GetClientRect(game, &cr);
    POINT tl = { 0, 0 }; ClientToScreen(game, &tl);

    WNDCLASSEX wc = { sizeof(wc) };
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"DiscordOverlay";
    RegisterClassEx(&wc);

    hwndOverlay = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
        WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP,
        wc.lpszClassName, L"", WS_POPUP,
        tl.x, tl.y, cr.right, cr.bottom,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwndOverlay) {
        UnregisterClassW(L"DiscordOverlay", GetModuleHandle(nullptr)); 
        return nullptr; 
    }

    SetLayeredWindowAttributes(hwndOverlay, 0, 255, LWA_ALPHA);

    ShowWindow(hwndOverlay, SW_SHOW);

    if (!CreateOverlayDevice(hwndOverlay, cr.right, cr.bottom)) {
        DestroyWindow(hwndOverlay);
        hwndOverlay = nullptr;
        UnregisterClassW(L"DiscordOverlay", GetModuleHandle(nullptr));
        return nullptr;
    }

    ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwndOverlay);
    ImGui_ImplDX11_Init(pd3dDevice, pd3dDeviceContext);

    return hwndOverlay;
}

void OverlayFrame() {
    if (!pd3dDevice || !pd3dDeviceContext || !swapChain || !mainRenderTargetView || !dcompDevice)
        return;
    if (!ImGui::GetCurrentContext())
        return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    Menu::drawMenu();
    DrawESP(swapChain);

    Updater::cacheEntities();
    Aimbot::Draw();
    Radar::Draw();

    ImGui::Render();

    pd3dDeviceContext->OMSetRenderTargets(1, &mainRenderTargetView, nullptr);
    const float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    pd3dDeviceContext->ClearRenderTargetView(mainRenderTargetView, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    swapChain->Present(0, 0);
    dcompDevice->Commit();
}

void TeardownOverlay() {
    while (ShowCursor(TRUE) < 0) {}

    if (ImGui::GetCurrentContext()) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (dcompVisual) { dcompVisual->Release();          dcompVisual = nullptr; }
    if (dcompTarget) { dcompTarget->Release();          dcompTarget = nullptr; }
    if (dcompDevice) { dcompDevice->Release();          dcompDevice = nullptr; }
    if (mainRenderTargetView) { mainRenderTargetView->Release(); mainRenderTargetView = nullptr; }
    if (swapChain) { swapChain->Release();            swapChain = nullptr; }
    if (pd3dDeviceContext) { pd3dDeviceContext->Release();    pd3dDeviceContext = nullptr; }
    if (pd3dDevice) { pd3dDevice->Release();           pd3dDevice = nullptr; }

    if (hwndOverlay && IsWindow(hwndOverlay)) {
        DestroyWindow(hwndOverlay);
        MSG msg;
        while (PeekMessage(&msg, hwndOverlay, 0, 0, PM_REMOVE)) {}
    }
    hwndOverlay = nullptr;

    UnregisterClassW(L"DiscordOverlay", GetModuleHandle(nullptr));
}