#pragma once
#include "winter/SnowmanSystem.h"
// A single owner for shared surfaces. Winter borrows them and never owns the season loop.
struct Simulation : SurfaceTools {
    Simulation(Settings &options, RECT bounds) : SurfaceTools(options, bounds), winter(*this) {}
    Simulation(const Simulation &) = delete;
    Simulation &operator=(const Simulation &) = delete;
    SnowballPhysics winter;
    static constexpr double step = 1. / 120;
    double remainder = 0;
    int ticks = 0;
    float mx = -500, my = -500, wx = 0, wy = 0;
    int hint = 0; // 0 = none, 1 = can grab/dig, 2 = can clean
    void setSeason(int s) {
        cfg[Season] = clamp(s, 0, int(SeasonCount) - 1);
        winter.held = -1;
        remainder = 0;
        hint = 0;
        wx = wy = 0;
        wind = gust = 0;
        next = time;
        winter.pendingSplits.clear();
        winter.balls.clear();
        airborne.clear();
        dust.clear();
        marks.clear();
        for (auto &b : shelves) {
            fill(b.heights.begin(), b.heights.end(), 0.f);
            fill(b.track.begin(), b.track.end(), 0.f);
            b.stains.clear();
            b.litter.clear();
            for (auto &rim : b.rims)
                rim = {};
            b.active = false;
        }
        populate(true);
    }
    void motion(float x, float y, float dt, bool shovel = false) {
        float dx = x - mx, dy = y - my, len = hypotf(dx, dy);
        if (len > 0 && len < 1400) {
            float speed = min(1.f, len / (max(dt, .005f) * 850)) * cfg[Mouse] * .01f;
            wx = dx / len * speed;
            wy = dy / len * speed;
            if (winter.held < 0 && cfg[Season] != Fireflies && (shovel || speed > .04f)) {
                int n = int(len / 7) + 1;
                for (int i = 1; i <= n; i++)
                    dig(mx + i * dx / n, my + i * dy / n, shovel ? 37 : 9,
                        shovel ? 1 : min(.56f, speed * .35f), true);
            }
        }
        mx = x;
        my = y;
        if (winter.held >= 0)
            winter.drag(x, y);
    }
    void advance(double seconds) {
        remainder += seconds;
        populate();
        while (remainder + 1e-10 >= step) {
            float dt = float(step);
            if (abs(wx) + abs(wy) > .01f) {
                int season = cfg[Season];
                float windScale = season == Rain ? .35f : season == Fireflies ? -.75f : 1.f;
                for (auto &p : airborne) {
                    float dx = p.x - mx, dy = p.y - my, d = dx * dx + dy * dy;
                    if (d > 8100)
                        continue;
                    float k = (1 - d / 8100) * dt * 620 * windScale;
                    if (season == Fireflies) {
                        float dist = max(8.f, sqrtf(d));
                        float mag = hypotf(wx, wy);
                        p.vx += (dx / dist) * mag * abs(k) * .32f;
                        p.vy += (dy / dist) * mag * abs(k) * .32f;
                    } else {
                        p.vx += k * (wx + dx * .018f * abs(wy));
                        p.vy += k * (wy + dy * .018f * abs(wx));
                    }
                }
                wx *= .91f;
                wy *= .91f;
            }
            if (cfg[Season] == Winter && !winter.balls.empty()) {
                winter.catchFlakes();
            }
            stepParticles(dt);
            if (++ticks % 4 == 0 && cfg[Season] != Fireflies)
                settle(dt * 4);
            if (!winter.balls.empty())
                winter.physics(dt);
            if (cfg[Season] == Winter)
                snowmen::assemble(winter);
            remainder -= step;
        }
    }
    void draw(Renderer &r) {
        float lead = float(remainder);
        r.season = float(cfg[Season]);
        r.simTime = time;
        drifts(r);
        winter.stains(r);
        drawMarks(r);
        winter.spheres(r, lead);
        if (cfg[Season] == Winter)
            snowmen::decorate(winter, r, lead);
        drawParticles(r, lead);
        if (hint && winter.held < 0) {
            float rad = hint == 2 ? 15.f : 12.f;
            float red = hint == 2 ? 1.f : .58f, green = hint == 2 ? .78f : .88f, blue = 1.f;
            r.add(mx, my, rad, rad, sprites::Hint, .72f, 0, 0, red, green, blue);
        }
    }
};
