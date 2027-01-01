#pragma once
#include "seasons/Particle.h"
namespace effects::Sakura {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float, float aux) {
    float wind = weather.wind;

    return {px, py, wind * .5f, 24 + z * 26, z, weather.randf() * 6.28f, 0, 0, 11, aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;
    float q = f.phase + time * (.73f + f.z);
    float speedScale = cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f);
    float sway = (cfg[Turb] * .65f + 26.f) * sinf(f.phase + time * (1.05f + f.z * .65f));
    float vx = (wind + sway) * (.45f + .7f * f.z);
    float vy = (24 + 26 * f.z + 7 * cosf(q * 1.2f)) * speedScale;
    f.vx += (vx - f.vx) * min(1.f, dt * 2.0f);
    f.vy += (vy - f.vy) * min(1.f, dt * 2.6f);
}
inline void draw(const Particle &f, Renderer &r, Settings &cfg, float x, float y, float time,
                 float sizeScale) {
    float z = f.z;
    float angle = f.phase + time * (1.1f + z * .9f) * (f.phase < 3.14f ? 1.f : -1.f);
    float rad = (5.f + z * 6.5f) * sizeScale;
    float flip = .34f + .66f * abs(cosf(f.phase * 1.5f + time * (2.2f + z)));
    float red, green, blue;
    seasonColor(cfg, 3, f.aux, red, green, blue);
    r.add(x, y, rad, rad, sprites::Petal, .58f + .38f * z, angle, f.aux, red, green, blue, flip);
}
} // namespace effects::Sakura
