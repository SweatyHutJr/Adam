#pragma once
#include "../Math/Types.h"          // <-- remove the self-include of "Memory.h"
#include <cstring>                  // std::memcpy
#include <cstdint>
#include <cstddef>
#include <string_view>
#include <initializer_list>         // <-- was missing (needed for readChain)
#include <excpt.h>
#include <cmath>
#if defined(_MSC_VER)
#  include <intrin.h>               // _ReadWriteBarrier
#endif

static constexpr size_t BONE_STRIDE = 0x20;
static constexpr int    MAX_BONES = 128;

struct BoneBuffer {
    alignas(16) unsigned char data[MAX_BONES * BONE_STRIDE];
};

inline BoneBuffer boneBuffer;       // <-- inline, not static (single instance, C++17)

namespace memory {

    std::uintptr_t GetModuleBase(std::string_view moduleName);
    std::uintptr_t ScanSig(std::string_view moduleName, std::string_view signature);

    template <typename T>
    T read(std::uintptr_t address) {
        if (!address) return T{};
        return *reinterpret_cast<T*>(address);
    }

    inline bool readRaw(std::uintptr_t address, void* out, size_t size) {
        if (!address || !out || !size) return false;
        __try {
            std::memcpy(out, reinterpret_cast<const void*>(address), size);
            _ReadWriteBarrier();
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    template <typename T>
    T readChain(std::uintptr_t base, std::initializer_list<std::ptrdiff_t> offsets) {
        std::uintptr_t addr = base;
        for (auto off : offsets) {
            if (!addr) return T{};
            addr = *reinterpret_cast<std::uintptr_t*>(addr + off);
        }
        return read<T>(addr);       // <-- was Read<T>  (capital R) — this was the bug
    }

    template <typename T>
    bool write(std::uintptr_t address, const T& value) {
        if (!address) return false;
        *reinterpret_cast<T*>(address) = value;
        return true;
    }

    inline bool getBonePosition(std::uintptr_t /*pawn*/, int boneIndex,
        Vector3& out, std::uintptr_t boneArray) {
        if (boneIndex < 0 || boneIndex >= MAX_BONES) return false;
        if (!boneArray) return false;

        Vector3 bone = read<Vector3>(boneArray + (size_t)boneIndex * BONE_STRIDE);

        if (std::isnan(bone.x) || std::isnan(bone.y) || std::isnan(bone.z)) return false;
        if (bone.x == 0.0f && bone.y == 0.0f && bone.z == 0.0f)              return false;
        if (std::abs(bone.x) > 15000.0f ||
            std::abs(bone.y) > 15000.0f ||
            std::abs(bone.z) > 15000.0f)                                     return false;

        out = bone;
        return true;
    }

    inline bool readBoneArray(std::uintptr_t boneArray, int maxBone) {
        if (!boneArray || maxBone <= 0 || maxBone > MAX_BONES) return false;
        return readRaw(boneArray, boneBuffer.data, (size_t)maxBone * BONE_STRIDE);
    }

    inline bool getBoneFromBuffer(int boneIndex, Vector3& out) {
        if (boneIndex < 0 || boneIndex >= MAX_BONES) return false;

        const float* p = reinterpret_cast<const float*>(
            boneBuffer.data + (size_t)boneIndex * BONE_STRIDE);

        float x = p[0], y = p[1], z = p[2];
        if (std::isnan(x) || std::isnan(y) || std::isnan(z)) return false;
        if (x == 0.0f && y == 0.0f && z == 0.0f)            return false;
        if (std::abs(x) > 15000.0f ||
            std::abs(y) > 15000.0f ||
            std::abs(z) > 15000.0f)                         return false;

        out = { x, y, z };
        return true;
    }
}