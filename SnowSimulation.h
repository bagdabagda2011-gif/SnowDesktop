#pragma once
#include "SnowmanSystem.h"
struct SnowSimulation : SnowmanSystem {
    using SnowmanSystem::SnowmanSystem;
    static constexpr double step = 1. / 120;
    double remainder = 0;
    int ticks = 0;
    float mx = -500, my = -500, wx = 0, wy = 0;
    void motion(float x, float y, float dt, bool shovel = false) {
        float dx = x - mx, dy = y - my, len = hypotf(dx, dy);
        if (len > 0 && len < 1400) {
            float speed = min(1.f, len / (max(dt, .005f) * 850)) * cfg[Mouse] * .01f;
            wx = dx / len * speed;
            wy = dy / len * speed;
            if (held < 0 && (shovel || speed > .04f)) {
                int n = int(len / 7) + 1;
                for (int i = 1; i <= n; i++)
                    dig(mx + i * dx / n, my + i * dy / n, shovel ? 37 : 9,
                        shovel ? 1 : min(.56f, speed * .35f), true);
            }
        }
        mx = x;
        my = y;
        if (held >= 0)
            drag(x, y);
    }
    void advance(double seconds) {
        remainder += seconds;
        populate();
        while (remainder + 1e-10 >= step) {
            float dt = float(step);
            if (abs(wx) + abs(wy) > .01f) {
                for (auto &p : snow) {
                    float dx = p.x - mx, dy = p.y - my, d = dx * dx + dy * dy;
                    if (d > 8100)
                        continue;
                    float k = (1 - d / 8100) * dt * 620;
                    p.vx += k * (wx + dx * .018f * abs(wy));
                    p.vy += k * (wy + dy * .018f * abs(wx));
                }
                wx *= .91f;
                wy *= .91f;
            }
            if (!balls.empty())
                for (auto &p : snow)
                    for (auto &b : balls) {
                        float r = radius(b), dx = p.x - b.x, dy = p.y - b.y;
                        if (dy <= 0 && dx * dx + dy * dy <= r * r &&
                            (&b != (held < 0 ? nullptr : &balls[held]))) {
                            b.m += (4 + p.z * 15) * cfg[Gain] * .01f;
                            p = make(false);
                            break;
                        }
                    }
            snowfall(dt);
            if (++ticks % 4 == 0)
                settle(dt * 4);
            physics(dt);
            assemble();
            remainder -= step;
        }
    }
    void draw(Renderer &r) {
        float lead = float(remainder);
        drifts(r);
        stains(r);
        spheres(r, lead);
        decorate(r, lead);
        flakes(r, lead);
    }
};
