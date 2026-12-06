#include <Windows.h>
#include "BHop.h"
#include "../../Memory/Memory.h"
#include "../../Core/globals.h"
#include <cstdint>
#include "../../Offsets/buttons.hpp"

namespace BHop {
    void run() {
        if (!BHop::config.enabled)
            return;

        if (!Globals::LocalPlayerPawn::localPlayer)
            return;

        if (!Globals::Modules::clientBase)
            return;

        if (Globals::LocalPlayerPawn::lifeState != 0)
            return;

        const std::uint32_t flags = Globals::LocalPlayerPawn::flags;
        const bool in_air = flags & (1 << 0);

        const bool space_pressed = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        const auto force_jump = memory::read<DWORD>(Globals::Modules::clientBase + cs2_dumper::buttons::jump);

        if (space_pressed && in_air) {
            memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::jump, 65537);
        }
        else if (space_pressed && !in_air) {
            memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::jump, 256);
        }
        else if (!space_pressed && force_jump == 65537) {
            memory::write(Globals::Modules::clientBase + cs2_dumper::buttons::jump, 256);
        }
    }
}