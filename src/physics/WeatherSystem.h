#pragma once
#include "app/Settings.h"
#include <cmath>
#include <random>
struct WeatherSystem {
    Settings &cfg;
    mt19937 rng{random_device{}()};
    double clockSeconds = 0;
    float time = 0, wind = 0, gust = 0, next = 0;
    float randf() { return (rng() >> 8) * (1.f / 16777216); }
    void weather(float dt) {
        clockSeconds += dt;
        time = float(clockSeconds);
        if (time > next) {
            gust = (randf() - .5f) * cfg[Turb] * 2;
            next = time + 2 + randf() * 7;
        }
        gust *= expf(-.7f * dt);
        wind = cfg[Wind] * (cfg[Direction] * .01f + .48f * sinf(time * .29f)) + gust;
    }
};
