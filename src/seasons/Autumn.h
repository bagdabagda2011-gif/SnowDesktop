#pragma once
#include "seasons/Particle.h"
namespace effects::Autumn {
inline Particle spawn(WeatherSystem &weather, float px, float py, float z, float, float aux) {
    float wind = weather.wind;

    return {px, py, wind * .6f, 36 + z * 34, z, weather.randf() * 6.28f, 0, 0, 10, aux};
}
inline void integrate(Particle &f, float dt, WeatherSystem &weather) {
    auto &cfg = weather.cfg;
    float wind = weather.wind, time = weather.time;
    float q = f.phase + time * (.73f + f.z);
    float speedScale = cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f);
    float sway = (cfg[Turb] * .72f + 34.f) * sinf(f.phase + time * (1.3f + f.z * .8f));
    float vx = (wind + sway) * (.48f + .75f * f.z);
    float vy = (36 + 34 * f.z + 10 * cosf(q * 1.4f)) * speedScale;
    f.vx += (vx - f.vx) * min(1.f, dt * 2.2f);
    f.vy += (vy - f.vy) * min(1.f, dt * 2.8f);
}
inline void draw(const Particle &f, Renderer &r, Settings &cfg, float x, float y, float time,
                 float sizeScale) {
    float z = f.z;
    float angle = f.phase + sinf(time * (1.5f + z) + f.phase) * 1.1f + time * .45f * (z - .5f);
    float rad = (7.f + z * 8.f) * sizeScale;
    float flip = .30f + .70f * abs(cosf(f.phase * 1.7f + time * (1.8f + z)));
    float red, green, blue;
    seasonColor(cfg, 2, f.aux, red, green, blue);
    if (cfg[Quality] > 1 && z > .55f)
        r.add(x + 2, y + 3, rad * .85f, rad * .55f, sprites::Oval, .09f, 0, 0, .08f, .05f, .04f);
    r.add(x, y, rad, rad, sprites::Leaf, .62f + .36f * z, angle, fmodf(f.phase * .41f, 1.f), red, green,
          blue, flip);
}
} // namespace effects::Autumn
