#pragma once
#include "Types.h"               // OK **only** because MathUtil.h lives in Math/
#include <cmath>

namespace MathUtil {
    inline QAngle calcAngle(const Vector3& src, const Vector3& dst) {
        QAngle angles{};
        float dx = dst.x - src.x;
        float dy = dst.y - src.y;
        float dz = dst.z - src.z;

        float hyp = std::sqrt(dx * dx + dy * dy);

        constexpr float RAD2DEG = 57.29577951308232f;
        angles.x = std::atan2(-dz, hyp) * RAD2DEG;
        angles.y = std::atan2(dy, dx) * RAD2DEG;
        angles.z = 0.0f;
        return angles;
    }
}