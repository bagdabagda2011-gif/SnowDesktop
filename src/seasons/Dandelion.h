#pragma once
#include "seasons/Particle.h"
namespace effects::Dandelion {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float, float aux) {
    float wind = weather.wind;

    return {px, py, wind * .8f, 10 + z * 18, z, weather.randf() * 6.28f, 0, 0, 12, aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;
    float speedScale = cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f);
    float sway = (cfg[Turb] * .85f + 24.f) * sinf(f.phase + time * (.75f + f.z * .5f));
    float thermal = -26.f * cfg[Lift] * .01f * sinf(f.phase * 1.7f + time * (.6f + f.z * .3f));
    float vx = (wind * 1.1f + sway) * (.45f + .8f * f.z);
    float vy = (9 + 15 * f.z + thermal) * speedScale;
    f.vx += (vx - f.vx) * min(1.f, dt * 1.8f);
    f.vy += (vy - f.vy) * min(1.f, dt * 2.2f);
}
inline void draw(const Particle &f, Renderer &r, Settings &, float x, float y, float time,
                 float sizeScale) {
    float z = f.z;
    float angle = clamp(f.vx * .008f, -.65f, .65f) + sinf(time * .8f + f.phase) * .32f;
    float rad = (8.f + z * 11.f) * sizeScale;
    float a = .60f + .37f * z;
    r.add(x, y, rad, rad, sprites::Seed, a, angle, f.phase);
}
} // namespace effects::Dandelion
