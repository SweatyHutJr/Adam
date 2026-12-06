#include <Windows.h>
#include "Menu.h"
#include "Overlay/Overlay.h"
#include "../Features/Bhop/Bhop.h"
#include "../Features/Thirdperson/Thirdperson.h" 
#include "ImGUI/imgui.h"
#include "../Features/Fov/Fov.h"
#include "../Features/Triggerbot/Triggerbot.h"
#include "../Features/Radar/Radar.h"
#include "../Features/Aimbot/Aimbot.h"
#include "../Features/AntiAim/AntiAim.h"

namespace Menu {

    void drawMenu() {
        static bool lastShow = false;

        if (GetAsyncKeyState(VK_INSERT) & 1)
            Menu::Config.showMenu = !Menu::Config.showMenu;

        if (Menu::Config.showMenu != lastShow && hwndOverlay) {
            LONG_PTR ex = GetWindowLongPtrW(hwndOverlay, GWL_EXSTYLE);
            if (Menu::Config.showMenu) {
                ex &= ~WS_EX_TRANSPARENT;
                SetWindowLongPtrW(hwndOverlay, GWL_EXSTYLE, ex);
                SetCapture(hwndOverlay);
                ClipCursor(nullptr);
                while (ShowCursor(TRUE) < 0) {}
            }
            else {
                ex |= WS_EX_TRANSPARENT;
                SetWindowLongPtrW(hwndOverlay, GWL_EXSTYLE, ex);
                if (GetCapture() == hwndOverlay)
                    ReleaseCapture();
                while (ShowCursor(FALSE) >= 0) {}
            }
            lastShow = Menu::Config.showMenu;
        }

        if (!Menu::Config.showMenu) return;

        ImGui::SetNextWindowSize(ImVec2(450, 550), ImGuiCond_FirstUseEver);
        ImGui::Begin("Cheat Menu", nullptr, ImGuiWindowFlags_NoCollapse);

        if (ImGui::BeginTabBar("MainTabBar")) {

            // ==========================================
            // COMBAT TAB
            // ==========================================
            if (ImGui::BeginTabItem("Combat")) {

                if (ImGui::CollapsingHeader("Aimbot", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##aimbot", &Aimbot::Config.enabled);
                    ImGui::Checkbox("FOV circle##aimbot", &Aimbot::Config.showFovCircle);
                    ImGui::Checkbox("Target teammates##aimbot", &Aimbot::Config.targetTeammates);
                    ImGui::Checkbox("Visible only##aimbot", &Aimbot::Config.visibleOnly);

                    ImGui::PushItemWidth(150);
                    ImGui::Combo("Aim Key##aimbot", &Aimbot::selectedAimKeyIndex, Aimbot::aimKeyNames, IM_ARRAYSIZE(Aimbot::aimKeyNames));
                    ImGui::SliderFloat("FOV##aimbot", &Aimbot::Config.fov, 1.0f, 90.0f, "%.1f");
                    ImGui::SliderFloat("Smooth##aimbot", &Aimbot::Config.smooth, 1.0f, 20.0f, "%.1f");
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                if (ImGui::CollapsingHeader("Triggerbot", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##trigger", &Triggerbot::Config.enabled);
                    ImGui::Checkbox("Team check##trigger", &Triggerbot::Config.teamCheck);

                    ImGui::PushItemWidth(150);
                    ImGui::SliderInt("Delay (ms)##trigger", &Triggerbot::Config.delay, 0, 500);
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                if (ImGui::CollapsingHeader("Anti-Aim", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##aa", &AntiAim::Config.enabled);
                    ImGui::Checkbox("Movement Fix##aa", &AntiAim::Config.moveFix);

                    ImGui::PushItemWidth(150);
                    // Spin removed, no Combo needed.
                    ImGui::SliderFloat("Pitch##aa", &AntiAim::Config.pitch, -89.f, 89.f);
                    ImGui::SliderFloat("Yaw Offset##aa", &AntiAim::Config.yawOffset, -180.f, 180.f);
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                ImGui::EndTabItem();
            }

            // ==========================================
            // VISUALS TAB
            // ==========================================
            if (ImGui::BeginTabItem("Visuals")) {

                if (ImGui::CollapsingHeader("ESP", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Team check##esp", &Menu::Config.teamCheck);
                    ImGui::Checkbox("Box##esp", &Menu::Config.showBox);
                    ImGui::Checkbox("Bones##esp", &Menu::Config.showBones);
                    ImGui::Checkbox("Names##esp", &Menu::Config.showNames);
                    ImGui::Checkbox("Health##esp", &Menu::Config.showHealth);
                    ImGui::Spacing();
                }

                if (ImGui::CollapsingHeader("Radar", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##radar", &Radar::Config.enabled);
                    ImGui::Checkbox("Team check##radar", &Radar::Config.teamCheck);

                    ImGui::PushItemWidth(150);
                    ImGui::SliderFloat("Range##radar", &Radar::Config.range, 500.f, 8000.f, "%.0f");
                    ImGui::SliderFloat("Size##radar", &Radar::Config.size, 50.f, 400.f, "%.0f");
                    ImGui::SliderFloat("Opacity##radar", &Radar::Config.opacity, 0.1f, 1.0f, "%.2f");
                    ImGui::SliderFloat("Offset X##radar", &Radar::Config.offsetX, -1000.f, 1000.f, "%.0f");
                    ImGui::SliderFloat("Offset Y##radar", &Radar::Config.offsetY, -1000.f, 1000.f, "%.0f");
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                if (ImGui::CollapsingHeader("FOV Changer", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##fov", &fovChanger::Config.enabled);

                    ImGui::PushItemWidth(150);
                    ImGui::SliderInt("FOV##fov", &fovChanger::Config.desiredFov, 50, 200);
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                ImGui::EndTabItem();
            }

            // ==========================================
            // MISC TAB
            // ==========================================
            if (ImGui::BeginTabItem("Misc")) {

                if (ImGui::CollapsingHeader("Movement", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("BHop", &BHop::config.enabled);
                    ImGui::Spacing();
                }

                if (ImGui::CollapsingHeader("Third Person", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Enable##tp", &Thirdperson::Config.enabled);

                    ImGui::PushItemWidth(150);
                    if (ImGui::Combo("Key##tp", &selectedKeyIndexThirdPerson, keyName, IM_ARRAYSIZE(keyName))) {
                        activeVkThirdPerson = keyCodesThirdPerson[selectedKeyIndexThirdPerson];
                    }
                    ImGui::SliderFloat("Distance##tp", &Thirdperson::Config.distance, 50.f, 400.f, "%.0f");
                    ImGui::PopItemWidth();
                    ImGui::Spacing();
                }

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }
}