#pragma once
#include "seasons/Effects.h"
struct ParticleSystem : WeatherSystem {
    RECT area;
    vector<Particle> airborne, dust;
    ParticleSystem(Settings &s, RECT a) : WeatherSystem{s}, area(a) {
        airborne.reserve(8000);
        dust.reserve(2048);
    }
    int scatterType(int fallback) const {
        return cfg[Season] == Rain ? 4 : (botanical(cfg[Season]) ? 5 : fallback);
    }
    size_t targetCount() const { return profiles[cfg[Season]].population(cfg[Count] * cfg[Rate] / 100); }
    Particle make(bool first) {
        float z = randf(), r = randf(), aux = randf();
        float px = area.left + randf() * (area.right - area.left);
        float py =
            area.top + ((first || cfg[Season] == Fireflies) ? randf() * (area.bottom - area.top) : -12);
        return effectsBySeason[cfg[Season]].spawn(*this, px, py, z, r, aux);
    }
    void populate(bool instant = false) {
        size_t n = targetCount();
        if (airborne.size() > n)
            airborne.resize(n);
        while (airborne.size() < n)
            airborne.push_back(make(instant || time < .1f));
    }
    void fall(Particle &f, float dt) {
        float w = float(area.right - area.left);
        float h = float(area.bottom - area.top);
        int season = cfg[Season];
        effectsBySeason[season].integrate(f, dt, *this);
        f.x += f.vx * dt;
        f.y += f.vy * dt;
        if (f.x < area.left - w || f.x >= area.right + w)
            f.x = area.left + fmodf(fmodf(f.x - area.left, w) + w, w);
        if (f.x < area.left)
            f.x += w;
        if (f.x >= area.right)
            f.x -= w;
        if (season == Fireflies || (season == Dandelion && f.y < area.top - 40)) {
            if (f.y < area.top)
                f.y += h;
            if (f.y >= area.bottom)
                f.y -= h;
        }
    }
    void drawParticles(Renderer &r, float lead) {
        int season = cfg[Season];
        float sizeScale = cfg[Size] * .01f;
        for (auto &f : airborne) {
            effectsBySeason[season].draw(f, r, cfg, f.x + lead * f.vx, f.y + lead * f.vy, time, sizeScale);
        }
        for (auto &f : dust) {
            float fade = clamp(1.f - f.age / 12.f, .25f, 1.f);
            float dx = f.x + lead * f.vx, dy = f.y + lead * f.vy;
            if (f.type == 4) {
                bool realDrop = f.aux > .5f;
                float dropFade =
                    realDrop ? clamp(1.f - f.age / 1.8f, .35f, 1.f) : clamp(1.f - f.age / .38f, 0.f, 1.f);
                float s = realDrop ? clamp(1.2f + sqrtf(f.mass) * .45f, 1.2f, 3.4f)
                                   : clamp(.9f + f.z * 1.15f, .9f, 2.2f);
                s *= cfg[DropSize] * .01f;
                r.add(dx, dy, s, s * (realDrop ? 1.15f : 1.f), sprites::Oval,
                      (realDrop ? .76f : .48f) * dropFade, 0, 0, realDrop ? .68f : .78f,
                      realDrop ? .88f : .91f, 1.f);
            } else if (f.type == 5) {
                float red, green, blue;
                seasonColor(cfg, season, f.aux, red, green, blue);
                if (season == Autumn) {
                    float s = clamp(6.f + sqrtf(f.mass) * 1.5f, 5.5f, 13.f) * sizeScale;
                    float flip = .34f + .66f * abs(cosf(f.phase * 1.6f));
                    r.add(dx, dy, s, s, sprites::Leaf, .92f * fade, f.phase, fmodf(f.z * 3.1f + f.aux, 1.f),
                          red, green, blue, flip);
                } else if (season == Sakura) {
                    float s = clamp(4.5f + sqrtf(f.mass) * 1.1f, 4.f, 10.f) * sizeScale;
                    float flip = .38f + .62f * abs(cosf(f.phase * 1.4f));
                    r.add(dx, dy, s, s, sprites::Petal, .90f * fade, f.phase, f.aux, red, green, blue,
                          flip);
                } else {
                    float s = clamp(4.5f + sqrtf(f.mass), 4.f, 9.5f) * sizeScale;
                    r.add(dx, dy, s, s, sprites::Seed, .78f * fade, f.phase, f.z);
                }
            } else if (f.type == 0) {
                float s = clamp(sqrtf(f.mass) * 1.65f + f.age * 3.5f, 2.5f, 14.f);
                r.add(dx, dy, s, s, sprites::Powder, .38f * fade);
            } else if (f.type == 3) {
                float s = clamp(sqrtf(f.mass) * 1.15f, 1.6f, 8.f);
                r.add(dx, dy, s, s, sprites::Ball, .95f * fade, f.phase, f.mass);
            } else {
                float s = clamp(sqrtf(f.mass), 1.4f, 9.f);
                r.add(dx, dy, s, s, sprites::Fluff, .9f * fade, f.phase);
            }
        }
    }
};
