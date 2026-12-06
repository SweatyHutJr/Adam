#pragma once
#include <cstdint>
#include <unordered_map>
#include "../Math/Types.h"

namespace Globals {
    namespace Modules {
        inline uintptr_t clientBase = 0;
        inline uintptr_t entityList = 0;
    }

    namespace LocalPlayerPawn {
        inline std::uintptr_t localPlayer = 0;
        inline int            health = 0;
        inline int            teamNum = 0;
        inline int            FOV = 0;
        inline std::uint8_t   lifeState = 0;
        inline std::uint32_t  flags = 0;
        inline std::uint32_t  isScoped = 0;
        inline Vector         origin = {};
        inline Vector         viewOffset = {};
    }

    namespace CameraServices {
        inline std::uintptr_t cameraServices = 0;
    }

    namespace View {
        inline QAngle viewAngles = {};
    }

    namespace Entity {}
    namespace World {}

    struct PlayerMeta {
        int     team = 0;
        char    name[128] = {};
        bool    nameValid = false;
        int     health = 0;
        uint8_t lifeState = 0;
        Vector  origin = {};
    };

    inline std::unordered_map<uintptr_t, PlayerMeta> playerMetaCache;
}