#pragma once
#include "seasons/Particle.h"
namespace effects::Fireflies {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float, float aux) {

    return {px,
            py,
            (weather.randf() - .5f) * 32,
            (weather.randf() - .5f) * 26,
            z,
            weather.randf() * 6.28f,
            0,
            0,
            13,
            aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;

    float driftX = (18.f + cfg[Turb] * .24f) * sinf(f.phase + time * (.55f + f.z * .45f)) + wind * .13f;
    float driftY = 22.f * cosf(f.phase * 1.3f + time * (.48f + f.z * .4f));
    f.vx += (driftX * cfg[Speed] * .01f - f.vx) * min(1.f, dt * 1.6f);
    f.vy += (driftY * cfg[Speed] * .01f - f.vy) * min(1.f, dt * 1.6f);
}
inline void draw(const Particle &f, Renderer &r, Settings &cfg, float x, float y, float time,
                 float sizeScale) {
    float z = f.z;
    float clock = time * cfg[PulseRate] * .01f;
    float pulse = .5f + .5f * sinf(f.phase * 2 + clock * (1.7f + z) + .8f * sinf(clock * .71f + f.phase));
    float glow = clamp((.21f + .79f * pulse * pulse) * cfg[Glow] * .01f, 0.f, 1.35f);
    float rad = (10 + z * 12) * sizeScale * (.78f + .34f * glow);
    float red, green, blue;
    seasonColor(cfg, 5, f.aux, red, green, blue);
    if (cfg[Quality] > 0)
        for (int j = 1; j <= 3; j++) {
            float lag = j * .065f, k = rad * (.45f - .08f * j);
            r.add(x - f.vx * lag, y - f.vy * lag, k, k, sprites::Glow, glow * (4 - j) * .052f, 0, 0, red,
                  green, blue);
        }
    r.add(x, y, rad, rad, sprites::Glow, min(1.f, glow * (.8f + .35f * z)), 0, 0, red, green, blue);
}
} // namespace effects::Fireflies
