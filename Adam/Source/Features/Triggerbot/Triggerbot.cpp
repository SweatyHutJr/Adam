#include "Triggerbot.h"
#include "../../Core/globals.h"
#include "../../Memory/Memory.h"
#include "../../Offsets/buttons.hpp"
#include "../../Offsets/client_dll.hpp"
#include "../../Offsets/offsets.hpp"
#include <Windows.h>

namespace Triggerbot {

    void Run() {
        if (!Globals::Modules::clientBase)
            return;

        if (!Triggerbot::Config.enabled) {
            if (Config.isTriggering) {
                memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::attack, 256);
                Config.isTriggering = false;
            }
            return;
        }

        auto localPawn = Globals::LocalPlayerPawn::localPlayer;
        if (!localPawn) {
            if (Config.isTriggering) {
                memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::attack, 256);
                Config.isTriggering = false;
            }
            return;
        }

        const int  localHealth = Globals::LocalPlayerPawn::health;
        const int  localTeam = Globals::LocalPlayerPawn::teamNum;
        const auto entityList = Globals::Modules::entityList;

        bool shouldShoot = false;

        if (localHealth > 0 && entityList) {
            int crosshairEntIndex = memory::read<int>(localPawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_iIDEntIndex);

            if (crosshairEntIndex != -1) {
                uintptr_t listEntry = memory::read<uintptr_t>(entityList + 0x8 * ((crosshairEntIndex & 0x7FFF) >> 9) + 0x10);

                if (listEntry) {
                    uintptr_t targetPawn = memory::read<uintptr_t>(listEntry + 0x70 * (crosshairEntIndex & 0x1FF));

                    if (targetPawn) {
                        int targetHealth = memory::read<int>(targetPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
                        int targetTeam = memory::read<int>(targetPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);

                        if (targetHealth > 0 && targetHealth <= 100) {
                            if (!Config.teamCheck || targetTeam != localTeam)
                                shouldShoot = true;
                        }
                    }
                }
            }
        }

        static DWORD crosshairEnterTime = 0;

        if (shouldShoot) {
            if (crosshairEnterTime == 0)
                crosshairEnterTime = GetTickCount64();

            DWORD elapsed = GetTickCount64() - crosshairEnterTime;
            if (elapsed < (DWORD)Config.delay)
                return;

            if (!Config.isTriggering) {
                memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::attack, 65537);
                Config.isTriggering = true;
            }
        }
        else {
            crosshairEnterTime = 0;

            if (Config.isTriggering) {
                memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::attack, 256);
                Config.isTriggering = false;
            }
        }
    }
}