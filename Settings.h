#pragma once
#include "WindowsIntegration.h"
enum Key {
    Mode,
    Monitor,
    Startup,
    Weather,
    Rate,
    Count,
    Size,
    Speed,
    Direction,
    Wind,
    Turb,
    Gravity,
    Density,
    Stick,
    Height,
    Gain,
    Melt,
    Throw,
    Mouse,
    Interact,
    Decor,
    Quality,
    Fps,
    Battery,
    PauseGame,
    Stats,
    Mod,
    Button,
    Hot,
    N
};
struct Settings {
    int val[N] = {0,   0, 0,   1,   85, 850, 100, 100, 25, 38, 42, 100, 100, 60, 88,
                  100, 2, 100, 100, 1,  1,   2,   60,  1,  1,  0,  0,   0,   0};
    int &operator[](int i) { return val[i]; }
};
