#include "Radar.h"
#include "../../Core/globals.h"
#include "../../Memory/Memory.h"
#include "../../Menu/Overlay/Overlay.h"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"
#include "../../Menu/ImGUI/imgui.h"

#include <cmath>

void Radar::Draw() {

    if (!Config.enabled) 
        return;

    if (!Globals::Modules::clientBase)
        return;

    const uintptr_t localPawn = Globals::LocalPlayerPawn::localPlayer;
    if (!localPawn)
        return;

    const Vector     localPos = Globals::LocalPlayerPawn::origin;
    const int        localTeam = Globals::LocalPlayerPawn::teamNum;
    const QAngle     va = Globals::View::viewAngles;

    const float      yawRad = va.y * (3.14159265f / 180.0f);
    const float      cy = cosf(yawRad);
    const float      sy = sinf(yawRad);

    const float      R = Config.size;
    const float      M = 20.0f;
    const float      CX = Config.offsetX + R + M;
    const float      CY = Config.offsetY + R + M;

    const float      range = Config.range;
    const float      k = R / range;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();

    const int bgAlpha = (int)(255.0f * Config.opacity);
    dl->AddCircleFilled(ImVec2(CX, CY), R, IM_COL32(20, 20, 20, bgAlpha));
    dl->AddCircle(ImVec2(CX, CY), R, IM_COL32(200, 100, 255, 255), 0, 1.5f);

    dl->PathArcTo(ImVec2(CX, CY), R, -1.5707963f - 0.5236f, -1.5707963f + 0.5236f, 24);
    dl->PathStroke(IM_COL32(100, 255, 100, 60), false, 2.0f);

    dl->AddCircleFilled(ImVec2(CX, CY), 5.0f, IM_COL32(100, 255, 100, 255));
    dl->AddCircle(ImVec2(CX, CY), 5.0f, IM_COL32(255, 255, 255, 220), 1.0f);

    for (uintptr_t pawn : cachedPawns) {

        if (pawn == localPawn)
            continue;

        auto mIt = Globals::playerMetaCache.find(pawn);
        if (mIt == Globals::playerMetaCache.end())
            continue;

        const auto& meta = mIt->second;

        if (Config.teamCheck && meta.team == localTeam)
            continue;

        if (meta.health <= 0 || meta.health > 100)
            continue;

        if (meta.lifeState != 0)
            continue;

        float dx = meta.origin.x - localPos.x;
        float dy = meta.origin.y - localPos.y;
        if (dx * dx + dy * dy > range * range)
            continue;

        float fwd = dx * cy + dy * sy;
        float right = dx * sy - dy * cy;

        float screenX = CX + right * k;
        float screenY = CY - fwd * k;

        ImU32 color = (meta.team == localTeam) ? IM_COL32(255, 200, 100, 255) : IM_COL32(255, 60, 60, 255);
        float dotSize = 1.5f + (meta.health / 100.0f) * 2.0f;
        dl->AddCircleFilled(ImVec2(screenX, screenY), dotSize, color);
    }
}