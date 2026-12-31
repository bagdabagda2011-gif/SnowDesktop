#pragma once
#include "SnowSimulation.h"
struct PerformanceMonitor {
    ULONGLONG last = GetTickCount64();
    int frames = 0;
    float fps = 0;
    wstring value = L"Сбор статистики…";
    bool tick(SnowSimulation &s) {
        ++frames;
        auto now = GetTickCount64();
        if (now - last < 1000)
            return false;
        float ms = float(now - last) / frames;
        fps = 1000 / ms;
        wchar_t str[220];
        swprintf_s(str, L"%.1f FPS    %.1f мс    %zu частиц    %zu комков    %zu опор", 1000 / ms, ms,
                   s.snow.size() + s.dust.size(), s.balls.size(), s.shelves.size());
        value = str;
        last = now;
        frames = 0;
        return true;
    }
};
