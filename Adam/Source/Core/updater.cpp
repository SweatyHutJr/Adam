#include <Windows.h>
#include "globals.h"
#include "updater.h"
#include "../Memory/Memory.h"
#include "../Offsets/buttons.hpp"
#include "../Offsets/client_dll.hpp"
#include "../Offsets/offsets.hpp"
#include "../Menu/Overlay/Overlay.h"

namespace Updater {

    void init() {
        Globals::Modules::clientBase = memory::GetModuleBase("client.dll");
    }

    void cache() {
        if (!Globals::Modules::clientBase)
            return;

        Globals::LocalPlayerPawn::localPlayer = memory::read<std::uintptr_t>(Globals::Modules::clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);

        const auto localPlayer = Globals::LocalPlayerPawn::localPlayer;
        if (!localPlayer)
            return;

        Globals::Modules::entityList = memory::read<uintptr_t>(Globals::Modules::clientBase + cs2_dumper::offsets::client_dll::dwEntityList);
        Globals::LocalPlayerPawn::origin = memory::read<Vector>(localPlayer + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
        Globals::LocalPlayerPawn::viewOffset = memory::read<Vector>(localPlayer + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset);
        Globals::View::viewAngles = memory::read<QAngle>(Globals::Modules::clientBase + cs2_dumper::offsets::client_dll::dwViewAngles);

        const uint8_t lifeState = memory::read<std::uint8_t>(localPlayer + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState);
        Globals::LocalPlayerPawn::lifeState = lifeState;

        if (lifeState != 0) {
            Globals::LocalPlayerPawn::health = 0;
            Globals::LocalPlayerPawn::teamNum = 0;
            Globals::LocalPlayerPawn::flags = 0;
            Globals::LocalPlayerPawn::isScoped = 0;
            Globals::CameraServices::cameraServices = 0;
            return;
        }

        Globals::LocalPlayerPawn::teamNum = static_cast<int>(memory::read<std::uint8_t>(localPlayer + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum));
        Globals::LocalPlayerPawn::health = memory::read<int>(localPlayer + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
        Globals::LocalPlayerPawn::flags = memory::read<std::uint32_t>(localPlayer + cs2_dumper::schemas::client_dll::C_BaseEntity::m_fFlags);

        Globals::CameraServices::cameraServices = memory::read<uintptr_t>(localPlayer + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pCameraServices);

        const auto cameraServices = Globals::CameraServices::cameraServices;
        if (!cameraServices)
            return;

        Globals::LocalPlayerPawn::isScoped = memory::read<uint32_t>(localPlayer + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_bIsScoped);
        Globals::LocalPlayerPawn::FOV = cs2_dumper::schemas::client_dll::CCSPlayerBase_CameraServices::m_iFOV;
    }

    void cacheEntities() {
        for (uintptr_t pawn : cachedPawns) {
            if (!pawn)
                continue;

            auto& meta = Globals::playerMetaCache[pawn];

            meta.team = memory::read<int>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
            meta.health = memory::read<int>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
            meta.lifeState = memory::read<uint8_t>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState);
            meta.origin = memory::read<Vector>(pawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
        }
    }
}