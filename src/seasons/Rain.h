#pragma once
#include "seasons/Particle.h"
namespace effects::Rain {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float, float aux) {
    float wind = weather.wind;

    return {px, py, wind * (1.1f + .4f * z), 540 + z * 420, z, weather.randf() * 6.28f, 0, 0, 9, aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;
    float q = f.phase + time * (.73f + f.z);
    float speedScale = cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f);
    float vx = wind * (1.15f + .55f * f.z) + cfg[Turb] * .12f * sinf(q);
    float vy = (560 + 440 * f.z) * speedScale;
    f.vx += (vx - f.vx) * min(1.f, dt * 6);
    f.vy += (vy - f.vy) * min(1.f, dt * 8);
}
inline void draw(const Particle &f, Renderer &r, Settings &, float x, float y, float, float sizeScale) {
    float z = f.z;
    float angle = atan2f(f.vy, f.vx);
    float len = (7.f + z * 14.f) * sizeScale;
    float a = .28f + .42f * z;
    float width = max(.022f, .076f / max(.55f, sizeScale));
    r.add(x, y, len, len * width, sprites::Rain, a, angle, 0, width);
}
} // namespace effects::Rain
