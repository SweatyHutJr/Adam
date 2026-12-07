#include "Aimbot.h"
#include "../../Core/globals.h"
#include "../../Memory/Memory.h"
#include "../../Menu/Overlay/Overlay.h"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"
#include "../../Menu/ImGUI/imgui.h"
#include <cmath>

namespace {
    QAngle calcAngle(const Vector3& src, const Vector3& dst) {
        QAngle angles;
        Vector3 delta = { dst.x - src.x, dst.y - src.y, dst.z - src.z };
        float hyp = sqrtf(delta.x * delta.x + delta.y * delta.y);
        angles.x = atan2f(-delta.z, hyp) * (180.0f / 3.14159265358979323846f);
        angles.y = atan2f(delta.y, delta.x) * (180.0f / 3.14159265358979323846f);
        angles.z = 0.0f;
        return angles;
    }
}

void Aimbot::Run() {
    if (!Config.enabled) 
        return;

    if (!Globals::Modules::clientBase) 
        return;

    const int aimKey = aimKeyCodes[selectedAimKeyIndex];
    if (!(GetAsyncKeyState(aimKey) & 0x8000)) 
        return;

    const uintptr_t localPawn = Globals::LocalPlayerPawn::localPlayer;
    if (!localPawn)
        return;

    if (Globals::LocalPlayerPawn::health <= 0)
        return;

    if (Globals::LocalPlayerPawn::lifeState != 0)
        return;

    const int localTeam = Globals::LocalPlayerPawn::teamNum;
    const QAngle currentAngle = Globals::View::viewAngles;

    const Vector locOrigin = Globals::LocalPlayerPawn::origin;
    const Vector locViewOffset = Globals::LocalPlayerPawn::viewOffset;
    const Vector3 localEye = { locOrigin.x + locViewOffset.x, locOrigin.y + locViewOffset.y, locOrigin.z + locViewOffset.z };

    float bestFov = Config.fov;
    Vector3 bestTargetPos = { 0, 0, 0 };
    bool targetFound = false;

    for (uintptr_t pawn : cachedPawns) {
        if (pawn == localPawn)
            continue;

        int team = localTeam;
        int health = 0;
        auto mIt = Globals::playerMetaCache.find(pawn);
        if (mIt != Globals::playerMetaCache.end()) {
            team = mIt->second.team;
            health = mIt->second.health;
        }
        else {
            health = memory::read<int>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
        }

        if (!Config.targetTeammates && team == localTeam)
            continue;

        if (health <= 0 || health > 100)
            continue;

        uintptr_t boneArray = 0;
        auto bit = boneArrayCache.find(pawn);
        if (bit != boneArrayCache.end()) boneArray = bit->second;

        if (boneArray == 0) {
            uintptr_t gsn = memory::read<uintptr_t>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
            if (gsn > 0x10000 && gsn < 0x00007FFFFFFFFFFF) {
                boneArray = memory::read<uintptr_t>(gsn + 0x1c0);
                if (boneArray > 0x10000 && boneArray < 0x00007FFFFFFFFFFF)
                    boneArrayCache[pawn] = boneArray;
            }
        }
        if (boneArray == 0) 
            continue;

        Vector3 headPos;

        if (!memory::readBoneArray(boneArray, 8))
            continue;

        if (!memory::getBoneFromBuffer(7, headPos))
            continue;

        if (Config.visibleOnly && team != localTeam) {
            bool isSpotted = memory::read<bool>(pawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_entitySpottedState + 0x8);
            if (!isSpotted)
                continue;
        }

        QAngle targetAngle = calcAngle(localEye, headPos);
        float fovX = std::abs(targetAngle.x - currentAngle.x);

        float dy = targetAngle.y - currentAngle.y;
        while (dy > 180.0f) dy -= 360.0f;
        while (dy < -180.0f) dy += 360.0f;
        float fovY = std::abs(dy);

        float totalFov = sqrtf(fovX * fovX + fovY * fovY);

        if (totalFov < bestFov) {
            bestFov = totalFov;
            bestTargetPos = headPos;
            targetFound = true;
        }
    }

    if (!targetFound)
        return;

    QAngle targetAngle = calcAngle(localEye, bestTargetPos);
    while (targetAngle.y > 180.0f) targetAngle.y -= 360.0f;
    while (targetAngle.y < -180.0f) targetAngle.y += 360.0f;

    QAngle newAngle;
    float smooth = (Config.smooth > 0.0f) ? Config.smooth : 1.0f;
    newAngle.x = currentAngle.x + (targetAngle.x - currentAngle.x) / smooth;
    newAngle.y = currentAngle.y + (targetAngle.y - currentAngle.y) / smooth;
    newAngle.z = 0.0f;

    memory::write(Globals::Modules::clientBase + cs2_dumper::offsets::client_dll::dwViewAngles, newAngle);
}

void Aimbot::Draw() {

    if (!Config.enabled || !Config.showFovCircle) 
        return;

    if (!Globals::Modules::clientBase) 
        return;

    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 center(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);

    constexpr float DEG2RAD = 3.14159265f / 180.0f;
    const float radius = (io.DisplaySize.y * 0.5f) * tanf(Config.fov * DEG2RAD) / tanf(45.0f * DEG2RAD);
    if (radius < 1.0f)
        return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddCircle(center, radius, IM_COL32(255, 255, 255, 200), 64, 1.5f);
    dl->AddCircle(center, radius - 1.0f, IM_COL32(0, 0, 0, 120), 64, 1.0f);
}