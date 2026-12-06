#pragma once
#include "../Math/Types.h"          // <-- the types live here now

inline bool worldToScreen(const Vector3& pos, Vector2& screen,
    const float matrix[16],
    int windowWidth, int windowHeight) {
    float w = matrix[12] * pos.x + matrix[13] * pos.y + matrix[14] * pos.z + matrix[15];
    if (w <= 0.01f) return false;

    float x = matrix[0] * pos.x + matrix[1] * pos.y + matrix[2] * pos.z + matrix[3];
    float y = matrix[4] * pos.x + matrix[5] * pos.y + matrix[6] * pos.z + matrix[7];

    screen.x = (windowWidth / 2.0f) * (x / w + 1.0f);
    screen.y = (windowHeight / 2.0f) * (1.0f - (y / w));
    return true;
}