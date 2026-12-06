#include <Windows.h>
#include "Memory.h"
#include <string>

namespace memory {

    std::uintptr_t GetModuleBase(std::string_view moduleName) {
        HMODULE h = GetModuleHandleA(std::string(moduleName).c_str());
        return reinterpret_cast<std::uintptr_t>(h);
    }

    std::uintptr_t ScanSig(std::string_view moduleName, std::string_view signature) {
        HMODULE h = GetModuleHandleA(std::string(moduleName).c_str());
        if (!h) return 0;

        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(h);
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<std::uintptr_t>(h) + dos->e_lfanew);
        auto* sec = IMAGE_FIRST_SECTION(nt);

        std::uint8_t bytes[256];
        bool         mask[256];
        int          n = 0;
        const char* p = signature.data();
        const char* endSig = p + signature.size();

        while (p < endSig && n < 256) {
            while (p < endSig && *p == ' ') ++p;
            if (p >= endSig) break;

            if (*p == '?') {
                bytes[n] = 0; mask[n] = false; ++n; ++p;
                if (p < endSig && *p == '?') ++p;
                continue;
            }

            auto hex = [](char c) -> std::uint8_t {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return 0;
                };
            bytes[n] = (hex(p[0]) << 4) | hex(p[1]);
            mask[n] = true;
            ++n;
            p += 2;
        }

        for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
            if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;

            auto* base = reinterpret_cast<std::uint8_t*>(h) + sec->VirtualAddress;
            auto* end = base + sec->Misc.VirtualSize;

            for (auto* cur = base; cur + n <= end; ++cur) {
                bool hit = true;
                for (int k = 0; k < n; ++k) {
                    if (mask[k] && cur[k] != bytes[k]) { hit = false; break; }
                }
                if (hit) return reinterpret_cast<std::uintptr_t>(cur);
            }
        }
        return 0;
    }
}
