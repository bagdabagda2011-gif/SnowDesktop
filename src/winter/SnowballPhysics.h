#pragma once
#include "surfaces/SurfaceTools.h"
struct Ball {
    float x, y, m, vx = 0, vy = 0, angle = 0, squash = 0;
    bool grounded = false;
    int level = 0;
};
struct SnowballPhysics {
    SurfaceTools &scene;
    explicit SnowballPhysics(SurfaceTools &surfaces) : scene(surfaces) {
        balls.reserve(48);
        pendingSplits.reserve(48);
    }

    vector<Ball> balls;
    struct PendingSplit {
        int idx;
        float vx, vy;
    };
    vector<PendingSplit> pendingSplits;
    int held = -1;
    float radius(const Ball &b) const { return sqrtf(b.m / (3.141593f * scene.density() * 1.15f)); }
    int ballAt(float x, float y) const {
        for (int i = int(balls.size()) - 1; i >= 0; i--) {
            auto &b = balls[i];
            if (hypotf(x - b.x, y - b.y) < radius(b) + 4)
                return i;
        }
        return -1;
    }

    bool canGrab(float x, float y) {
        if (scene.cfg[Season] != Winter)
            return false;
        if (ballAt(x, y) >= 0)
            return true;
        auto b = scene.at(x, y, 8);
        return b && y <= b->y + 8 && b->heights[b->cell(x)] > .35f && balls.size() < 48;
    }
    bool grab(float x, float y) {
        held = ballAt(x, y);
        if (held >= 0)
            return true;
        if (!canGrab(x, y))
            return false;
        float m = scene.dig(x, y, 12, 1, false);
        if (m <= 0)
            return false;
        held = balls.size();
        balls.push_back({x, y, m});
        return true;
    }
    void drag(float x, float y) {
        if (held < 0)
            return;
        auto &b = balls[held];
        float dx = x - b.x, dy = y - b.y;
        int n = clamp(int(hypotf(dx, dy) / 4) + 1, 1, 1000);
        for (int i = 0; i < n; i++) {
            float r = radius(b);
            b.x += dx / n;
            b.y += dy / n;
            b.angle += dx / n / max(2.f, r);
            b.m += scene.dig(b.x, b.y, max(9.f, r), 1, false);
        }
        for (auto &s : scene.shelves)
            if (!s.kind && x >= s.x && x < s.x + s.w)
                b.y = min(b.y, s.y - radius(b));
        b.vx = b.vy = 0;
        b.grounded = false;
    }
    void release(float vx, float vy) {
        if (held < 0)
            return;
        auto &b = balls[held];
        float k = scene.cfg[Throw] * .01f / (1 + b.m / 52000);
        b.vx = clamp(vx * k, -4600.f, 4600.f);
        b.vy = clamp(vy * k, -4600.f, 4600.f);
        held = -1;
    }
    void burst(Ball &b, float m) {
        if (m <= 0)
            return;
        float rad = radius(b);
        scene.addMark(b.x, b.y, max(12.f, rad * 1.55f), .58f);
        int n = clamp(int(sqrtf(m) * 1.85f), 8, 96);
        float baseAngle = atan2f(b.vy, b.vx);
        float speed = hypotf(b.vx, b.vy);
        for (int i = 0; i < n; i++) {
            float roll = scene.randf();
            int type = roll < .22f ? 0 : roll < .66f ? 2 : 3;
            float spread = speed > 140 ? (scene.randf() - .5f) * 3.8f : scene.randf() * 6.283f;
            float t = speed > 140 ? baseAngle + spread : spread;
            float s = (type == 0   ? 55.f
                       : type == 3 ? 130.f
                                   : 90.f) +
                      scene.randf() * (type == 0   ? 140.f
                                       : type == 3 ? 250.f
                                                   : 210.f);
            scene.spill(b.x + (scene.randf() - .5f) * rad * .5f, b.y - 2, m / n, cosf(t) * s + b.vx * .18f,
                        sinf(t) * s - 95 + b.vy * .09f, type);
        }
    }
    void shatter(Ball &b, float dirX, float dirY) {
        float m = b.m;
        if (m <= 0)
            return;
        float r = radius(b);
        if (m > 900 && balls.size() < 45) {
            int pieces = m > 2200 ? 3 : 2;
            float chunkTotal = m * .55f;
            float each = chunkTotal / pieces;
            float baseX = b.x, baseY = b.y;
            float baseVx = b.vx, baseVy = b.vy;
            burst(b, m - chunkTotal);
            b.m = 0;
            for (int i = 0; i < pieces && balls.size() < 48; i++) {
                float off = (float(i) - float(pieces - 1) * .5f);
                float sx = baseX + off * r * .72f;
                float sy = baseY - r * .25f;
                float svx = dirX * 140.f + off * (135.f + scene.randf() * 90.f) + baseVx * .28f;
                float svy = min(-110.f, dirY * 140.f - 140.f - scene.randf() * 110.f) + baseVy * .15f;
                balls.push_back({sx, sy, each, svx, svy, scene.randf() * 6.28f, .18f});
            }
            return;
        }
        burst(b, m);
        b.m = 0;
    }
    void stampTrack(Shelf &s, float x, float width, float strength) {
        int c0 = s.cell(x - width);
        int c1 = s.cell(x + width);
        for (int i = c0; i <= c1; i++) {
            float dx = abs(s.x + (i + .5f) * s.pitch - x) / max(1.f, width);
            if (dx <= 1.f)
                s.track[i] = min(1.f, s.track[i] + strength * (1.f - dx * dx));
        }
    }
    void splat(Ball &b, Shelf &s) {
        float r = radius(b), t = atan2f(b.vy, b.vx);
        float x = clamp((b.x - s.x) / s.w, .12f, .88f), y = clamp((b.y - s.y) / s.h, .12f, .88f);
        float m = b.m * clamp(.31f + scene.cfg[Stick] * .005f - r * .0008f, .25f, .85f);
        if (s.stains.size() >= 24)
            s.stains.front().m += m;
        else
            s.stains.push_back({x, y, m, t, scene.randf() * 6, 0});
        scene.addMark(b.x, b.y, max(12.f, r * 1.8f), .54f, .88f, .95f, 1.f);
        burst(b, b.m - m);
        b.m = 0;
    }
    void stains(Renderer &r) {
        for (auto &b : scene.shelves)
            if (b.roof)
                for (auto &s : b.stains) {
                    float x = b.x + b.w * s.x, y = b.y + b.h * s.y;
                    if (!b.visible[b.cell(x)])
                        continue;
                    float rad = min(b.w * .88f, sqrtf(s.m / scene.density()) * .95f);
                    int drops = clamp(int(8 + rad * .35f), 9, 18);
                    for (int i = 1; i <= drops; i++) {
                        float a = s.t + 2.1f * sinf(i * 3.7f + s.seed);
                        float d = rad * (.68f + .62f * abs(sinf(i * 2.1f + s.seed)));
                        float size = rad * (.08f + .16f * abs(cosf(i * 1.3f + s.seed)));
                        float stretch = i <= 4 ? 1.45f : 1.f;
                        r.add(x + cosf(a) * d, y + sinf(a) * d, size * stretch, size, sprites::Ball, 1, a);
                    }
                    r.add(x + 1, y + 2, rad * 1.04f, rad * 1.04f, sprites::Oval, .34f, 0, 0, .09, .18, .29);
                    r.add(x, y, rad, rad, sprites::Stain, 1, s.t, s.seed);
                }
    }
    void impact(Ball &b, Shelf &s, float power) {
        float r = radius(b);
        if (power > 55) {
            b.squash = min(.32f, power * .0007f);
            stampTrack(s, b.x, max(6.f, r * 1.25f), min(.85f, power * .0022f));
        }
        if (power > 590) {
            shatter(b, 0.f, -1.f);
        } else if (power > 255 && scene.cfg[Stick] > 20) {
            if (s.kind == 2 && s.stains.size() < 24) {
                float sx = clamp((b.x - s.x) / s.w, .05f, .95f);
                s.stains.push_back({sx, 0.f, b.m * .35f, -1.5708f, scene.randf() * 6, 1});
                int n = max(1, int(r));
                for (int i = -n; i <= n; i++)
                    scene.deposit(s, b.x + i, b.m * .65f / (2 * n + 1));
            } else {
                int n = max(1, int(r));
                for (int i = -n; i <= n; i++)
                    scene.deposit(s, b.x + i, b.m / (2 * n + 1));
            }
            scene.addMark(b.x, s.top(b.x), max(10.f, r * 1.45f), .48f);
            b.m = 0;
        } else {
            if (power > 420 && b.m > 40) {
                float chip = b.m * .18f;
                burst(b, chip);
                b.m -= chip;
            } else if (power > 110 && b.m > 16) {
                float puff = min(b.m * .08f, power * .025f);
                int cnt = clamp(int(puff * .6f), 2, 10);
                for (int i = 0; i < cnt; i++) {
                    int type = (i & 1) ? 0 : 3;
                    scene.spill(b.x + (scene.randf() - .5f) * r * 1.4f, b.y + r * .6f, puff / cnt,
                                (scene.randf() - .5f) * 145 + b.vx * .18f, -28 - scene.randf() * 75, type);
                }
                scene.addMark(b.x, s.top(b.x), max(7.f, r * 1.15f), .38f);
                b.m -= puff;
            }
            b.vy = power > 85 ? -abs(b.vy) * .30f : 0;
            b.vx *= power > 85 ? .78f : .972f;
            b.grounded = b.vy == 0;
        }
    }
    void flight(Ball &b, float dt) {
        float r = radius(b);
        b.grounded = false;
        b.squash *= expf(-9.f * dt);
        b.vy += scene.cfg[Gravity] * 9.8f * dt;
        float damp = 1 - dt * .15f;
        b.vx *= damp;
        b.vy *= damp;
        float speed = hypotf(b.vx, b.vy);
        if (speed > 500 && b.m > 10 && scene.randf() < .42f) {
            int trailType = scene.randf() < .45f ? 0 : 3;
            scene.spill(b.x, b.y, .32f, b.vx * .1f, b.vy * .1f, trailType);
            b.m -= .32f;
        }
        int steps = max(1, int(ceilf(speed * dt / 1.5f)));
        for (int j = 0; j < steps; j++) {
            float px = b.x, py = b.y;
            b.x += b.vx * dt / steps;
            b.y += b.vy * dt / steps;
            b.angle += (b.x - px) / max(r, 1.f);
            if (r * 2 >= scene.area.right - scene.area.left) {
                burst(b, b.m);
                b.m = 0;
                return;
            }
            if (b.x < scene.area.left + r || b.x > scene.area.right - r) {
                b.x = clamp(b.x, scene.area.left + r, scene.area.right - r);
                b.vx *= -.5f;
            }
            if (b.y < scene.area.top + r) {
                b.y = scene.area.top + r;
                b.vy = abs(b.vy) * .45f;
            }
            for (auto &s : scene.shelves) {
                if (!s.roof || max(px, b.x) + r < s.x || min(px, b.x) - r > s.x + s.w)
                    continue;
                int c0 = s.cell(b.x - (s.kind == 1 ? r : 0));
                int c1 = s.cell(b.x + (s.kind == 1 ? r : 0));
                bool anyVis = false;
                for (int ci = c0; ci <= c1; ci++)
                    if (s.visible[ci]) {
                        anyVis = true;
                        break;
                    }
                if (!anyVis)
                    continue;
                float top = s.top(b.x);
                if (s.kind == 1 && speed > 90) {
                    if (sweepDisk(px, py, b.x, b.y, r, s, top)) {
                        splat(b, s);
                        return;
                    }
                }
                bool down = b.vy >= 0 && b.y + r >= top && (py + r <= top + max(3.f, r * .25f) || !s.kind);
                if (down) {
                    b.y = top - r;
                    impact(b, s, abs(b.vy) * (1 + r * .004f));
                    return;
                }
            }
            if (b.y > scene.area.bottom + r) {
                burst(b, b.m);
                b.m = 0;
                return;
            }
        }
    }
    void pairs() {
        for (int i = 0; i < int(balls.size()); i++)
            for (int j = 0; j < i; j++) {
                Ball &a = balls[i];
                Ball &b = balls[j];
                if (!a.m || !b.m || i == held || j == held)
                    continue;
                float x = a.x - b.x, y = a.y - b.y, d = max(.001f, hypotf(x, y)),
                      sep = radius(a) + radius(b) - d;
                if (sep < 0)
                    continue;
                x /= d;
                y /= d;
                float v = (a.vx - b.vx) * x + (a.vy - b.vy) * y;
                float fa = b.m / (a.m + b.m), fb = 1 - fa;
                if (v < 0) {
                    float hitSpeed = -v;
                    a.vx -= 1.48f * v * x * fa;
                    a.vy -= 1.48f * v * y * fa;
                    b.vx += 1.48f * v * x * fb;
                    b.vy += 1.48f * v * y * fb;
                    if (hitSpeed > 1100 && min(a.m, b.m) > 120) {
                        float mx = (a.x + b.x) * .5f, my = (a.y + b.y) * .5f;
                        scene.addMark(mx, my, max(12.f, (radius(a) + radius(b)) * .72f), .45f);
                        float chipA = a.m * .12f, chipB = b.m * .12f;
                        a.m -= chipA;
                        b.m -= chipB;
                        Ball tmp{mx, my, chipA + chipB, (a.vx + b.vx) * .3f, (a.vy + b.vy) * .3f};
                        burst(tmp, chipA + chipB);
                        if (hitSpeed > 1750 && a.m > 900)
                            pendingSplits.push_back({i, x, y});
                        if (hitSpeed > 1750 && b.m > 900)
                            pendingSplits.push_back({j, -x, -y});
                    }
                }
                a.x += sep * x * fa;
                a.y += sep * y * fa;
                b.x -= sep * x * fb;
                b.y -= sep * y * fb;
            }
    }
    void catchFlakes() {
        struct CatchBall {
            size_t idx;
            float x, y, r, r2;
        };
        CatchBall cache[64];
        size_t count = 0;
        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        for (size_t i = 0; i < balls.size() && count < 64; i++) {
            if (int(i) == held)
                continue;
            const auto &b = balls[i];
            if (b.m <= 0)
                continue;
            float r = radius(b);
            cache[count++] = {i, b.x, b.y, r, r * r};
            minX = min(minX, b.x - r);
            maxX = max(maxX, b.x + r);
            minY = min(minY, b.y - r);
            maxY = max(maxY, b.y);
        }
        if (count > 0) {
            const float gainScale = scene.cfg[Gain] * .01f;
            for (auto &p : scene.airborne) {
                if (p.y > maxY || p.y < minY || p.x < minX || p.x > maxX)
                    continue;
                for (size_t i = 0; i < count; i++) {
                    auto &c = cache[i];
                    float dy = p.y - c.y;
                    if (dy > 0 || dy < -c.r)
                        continue;
                    float dx = p.x - c.x;
                    if (dx * dx + dy * dy <= c.r2) {
                        auto &b = balls[c.idx];
                        b.m += (4 + p.z * 15) * gainScale;
                        c.r = radius(b);
                        c.r2 = c.r * c.r;
                        minX = min(minX, c.x - c.r);
                        maxX = max(maxX, c.x + c.r);
                        minY = min(minY, c.y - c.r);
                        p = scene.make(false);
                        break;
                    }
                }
            }
        }
    }
    void physics(float dt) {
        int sub = 1;
        for (auto &b : balls)
            if (b.m > 0)
                sub = max(sub, int(hypotf(b.vx, b.vy) * dt / max(1.f, radius(b) * .55f)) + 1);
        sub = min(64, sub);
        for (int k = 0; k < sub; k++) {
            int ballCount = int(balls.size());
            for (int i = 0; i < ballCount; i++)
                if (i != held && balls[i].m > 0)
                    flight(balls[i], dt / sub);
            pairs();
        }
        if (!pendingSplits.empty()) {
            for (auto &sp : pendingSplits)
                if (sp.idx >= 0 && sp.idx < int(balls.size()) && sp.idx != held && balls[sp.idx].m > 900)
                    shatter(balls[sp.idx], sp.vx, sp.vy);
            pendingSplits.clear();
        }
        for (int i = int(balls.size()) - 1; i >= 0; i--)
            if (!balls[i].m) {
                balls.erase(balls.begin() + i);
                if (held > i)
                    held--;
            }
    }
    void spheres(Renderer &r, float lead) {
        for (auto &b : balls) {
            float rad = radius(b), x = b.x + lead * b.vx, y = b.y + lead * b.vy;
            float stretch = b.grounded ? 0.f : clamp((abs(b.vy) - 180.f) * .00022f, 0.f, .14f);
            if (b.grounded)
                r.add(x, y + rad, rad * 1.32f, rad * .26f, sprites::Oval, .34f, 0, 0, .11, .21, .35);
            r.add(x, y, rad * (1 + b.squash - stretch * .5f), rad * (1 - b.squash + stretch), sprites::Ball,
                  1, b.angle, b.m);
        }
    }
};
