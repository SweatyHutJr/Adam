#pragma once

namespace Radar {

    void Draw();

    struct Config_t {
        bool  enabled = false;
        bool  teamCheck = true;
        float range = 3000.0f;
        float size = 150.0f;
        float opacity = 0.70f;
        float offsetX = 0.0f;
        float offsetY = 0.0f;
    }; inline Config_t Config;


}