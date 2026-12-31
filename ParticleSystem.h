#pragma once
#include "WeatherSystem.h"
#include "Renderer.h"
struct Flake {
    float x, y, vx, vy, z, phase, mass, age;
    int type;
};
struct ParticleSystem : WeatherSystem {
    RECT area;
    vector<Flake> snow, dust;
    ParticleSystem(Settings &s, RECT a) : WeatherSystem{s}, area(a) {
        snow.reserve(8000);
        dust.reserve(2048);
    }
    Flake make(bool first) {
        float z = randf(), r = randf();
        return {area.left + randf() * (area.right - area.left),
                area.top + (first ? randf() * (area.bottom - area.top) : -8),
                wind,
                27 + z * 68,
                z,
                randf() * 6.28f,
                0,
                0,
                z < .36f               ? 0
                : r < .34f && z < .89f ? 1
                                       : 2};
    }
    void populate() {
        size_t n = cfg[Count] * cfg[Rate] / 100;
        if (snow.size() > n)
            snow.resize(n);
        while (snow.size() < n)
            snow.push_back(make(time < .1f));
    }
    void fall(Flake &f, float dt) {
        float q = f.phase + time * (.73f + f.z);
        float vx = (wind + cfg[Turb] * (.36f * sinf(q + f.y * .009f) + .21f * cosf(f.x * .014f - time))) *
                   (.38f + f.z);
        f.vx += (vx - f.vx) * dt * 2;
        f.vy += ((27 + 68 * f.z + 7 * sinf(q)) * cfg[Speed] * .01f * sqrtf(cfg[Gravity] * .01f) - f.vy) *
                dt * 3;
        f.x += f.vx * dt;
        f.y += f.vy * dt;
        if (f.x < area.left)
            f.x += area.right - area.left;
        if (f.x >= area.right)
            f.x -= area.right - area.left;
    }
    void flakes(Renderer &r, float lead) {
        for (auto &f : snow) {
            float z = f.z, t = f.phase + time * (.4f + z) * (f.phase < 3 ? 1 : -1);
            float radius = (1.3f + z * z * 7 + (f.type == 1 ? 2 : 0)) * cfg[Size] * .01f;
            float x = f.x + lead * f.vx, y = f.y + lead * f.vy;
            float a = .36f + .48f * z + .14f * powf(max(0.f, cosf(t * 1.7f)), 48);
            if (cfg[Quality] > 1 && z > .6f)
                r.add(x + 1, y + 1, radius, radius, 6, .085f, 0, 0, .15, .3, .45);
            r.add(x, y, radius, radius * (.84f + .16f * cosf(t)), cfg[Quality] ? f.type : 0, a, t,
                  f.phase * .15f, .42f / radius);
        }
        for (auto &f : dust) {
            float s = clamp(sqrtf(f.mass), 1.4f, 9.f);
            r.add(f.x + lead * f.vx, f.y + lead * f.vy, s, s, 2, .9f);
        }
    }
};
