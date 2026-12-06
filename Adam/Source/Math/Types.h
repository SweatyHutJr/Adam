#pragma once
#include <cstdint>

struct Vector
{
    float x, y, z;
};

struct Vector2 { 
    float x, y; 
};

struct Vector3 {
    float x, y, z;
};

struct QAngle {
    float x, y, z;
};   // matches math.cpp usage (.x/.y/.z)

struct oldOrigin { 
    float cords[3]; 
};

struct nameBuf {
    char data[128];
};


struct PlayerMeta {
    int  team = 0;
    char name[128] = {};
    bool nameValid = false;
};