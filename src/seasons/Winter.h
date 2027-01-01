#pragma once
#include "seasons/Particle.h"
namespace effects::Winter {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float r, float aux) {
    float wind = weather.wind;
    auto &cfg = weather.cfg;
    return {px,          py, wind,
            27 + z * 68, z,  weather.randf() * 6.28f,
            0,           0,  z < .36f ? 0 : r < cfg[CrystalShare] * .01f && z < .89f ? 1 : 2,
            aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;
    float q = f.phase + time * (.73f + f.z);
    float speedScale = cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f);
    float vx = (wind + cfg[Turb] * (.36f * sinf(q + f.y * .009f) + .21f * cosf(f.x * .014f - time))) *
               (.38f + f.z);
    f.vx += (vx - f.vx) * dt * 2;
    f.vy += ((27 + 68 * f.z + 7 * sinf(q)) * speedScale - f.vy) * dt * 3;
}
inline void draw(const Particle &f, Renderer &r, Settings &cfg, float x, float y, float time,
                 float sizeScale) {
    float z = f.z;
    float t = f.phase + time * (.4f + z) * (f.phase < 3 ? 1 : -1);
    float radius = (1.3f + z * z * 7 + (f.type == 1 ? 2 : 0)) * sizeScale;
    float a = .36f + .48f * z + .14f * powf(max(0.f, cosf(t * 1.7f)), 48);
    if (cfg[Quality] > 1 && z > .6f)
        r.add(x + 1, y + 1, radius * 1.06f, radius * 1.06f, sprites::Oval, .13f, 0, 0, .15, .3, .45);
    r.add(x, y, radius, radius * (.84f + .16f * cosf(t)), cfg[Quality] ? f.type : 0, a, t, f.phase * .15f,
          .42f / radius);
}
} // namespace effects::Winter
