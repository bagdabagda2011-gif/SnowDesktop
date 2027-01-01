#pragma once
#include "windows/WindowsIntegration.h"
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
    WindowRoofs,
    Season,
    CrystalShare,
    DropSize,
    LeafPalette,
    PetalTint,
    Lift,
    Glow,
    PulseRate,
    PoolDepth,
    AdaptiveFps,
    FixedFps,
    N
};
// INI keys use these IDs. Append options without reordering existing ones.
static_assert(WindowRoofs == 29 && Season == 30 && PoolDepth == 38 && AdaptiveFps == 39 && FixedFps == 40);
struct Settings {
    int val[N]{};
    Settings() {

        val[Weather] = 1;
        val[Rate] = 85;
        val[Count] = 850;
        val[Size] = 100;
        val[Speed] = 100;
        val[Direction] = 25;
        val[Wind] = 38;
        val[Turb] = 42;
        val[Gravity] = 100;
        val[Density] = 100;
        val[Stick] = 60;
        val[Height] = 88;
        val[Gain] = 100;
        val[Melt] = 2;
        val[Throw] = 100;
        val[Mouse] = 100;
        val[Interact] = 1;
        val[Decor] = 1;
        val[Quality] = 2;
        val[Fps] = 60;
        val[FixedFps] = 60;
        val[Battery] = 1;
        val[PauseGame] = 1;

        val[WindowRoofs] = 1;

        val[CrystalShare] = 34;
        val[DropSize] = 100;

        val[Lift] = 100;
        val[Glow] = 100;
        val[PulseRate] = 100;
        val[PoolDepth] = 12;
    }
    int &operator[](int i) { return val[i]; }
    int operator[](int i) const { return val[i]; }
    int targetFps(bool interacting, bool onBattery) const {
        if (!val[AdaptiveFps])
            return val[FixedFps];
        if (onBattery && val[Battery])
            return min(val[Fps], 20);
        return interacting ? val[Fps] : min(val[Fps], 25);
    }
};
