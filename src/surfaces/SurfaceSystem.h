#pragma once
#include "surfaces/Water.h"
#include "surfaces/Botanical.h"
struct SurfaceSystem : CollisionSystem {
    using CollisionSystem::CollisionSystem;
    bool settleFlip = false;
    float density() const { return cfg.val[Density] * .01f; }
    vector<Mark> marks;
    void addMark(float x, float y, float r, float life = .52f, float red = .9f, float green = .96f,
                 float blue = 1.f) {
        if (marks.size() >= 96)
            marks.erase(marks.begin());
        marks.push_back({x, y, max(4.f, r), 0.f, life, red, green, blue});
    }
    void spill(float x, float y, float m, float vx = 0, float vy = 0, int type = 2) {
        if (m <= 0)
            return;
        if (dust.size() >= 2048) {
            // Decorative spray expires without depositing. Never merge real water into spray.
            auto &target = dust[rng() % dust.size()];
            if (target.type == 4 && target.aux < .5f)
                target = {x, y, vx, vy, randf(), 0, m, 0, type, 1};
            else
                target.mass += m;
            return;
        }
        float z = randf(), aux = type == 4 ? 1.f : randf();
        dust.push_back({x, y, vx, vy, z, randf() * 6.28f, m, 0, type, aux});
    }
    void flushRims(Shelf &b) {
        water::discharge(b, [&](float x, float y, float mass) { spill(x, y + 2, mass, 0, 20, 4); });
    }
    void rainSplash(float x, float y, float z) {
        if (marks.size() < 90)
            addMark(x, y, 6.f + z * 9.f, .34f, .72f, .89f, 1.f);
        int drops = 2;
        for (int i = 0; i < drops && dust.size() < 2048; i++) {
            float vx = (randf() - .5f) * 115.f + wind * .08f;
            float vy = -75.f - randf() * 95.f;
            dust.push_back({x, y - 1.f, vx, vy, randf(), 0, 1.f, 0, 4, 0});
        }
    }
    void deposit(Shelf &b, float x, float m) {
        int i = b.cell(x);
        b.heights[i] += m / (b.pitch * density());
        if (b.track[i] > 0)
            b.track[i] = max(0.f, b.track[i] - m / (b.pitch * density() * 6.f));
        b.active = true;
    }
    void sync(const vector<Box> &boxes) {
        vector<Shelf> fresh;
        fresh.reserve(boxes.size());
        for (auto &original : boxes) {
            // Disabled roofs still occlude the desktop and lower windows.
            Box box = original;
            if (box.kind == 2 && !cfg[WindowRoofs])
                box.roof = false;
            auto old = find_if(shelves.begin(), shelves.end(), [&](auto &b) { return b.id == box.id; });
            if (old == shelves.end()) {
                fresh.emplace_back(box);
                continue;
            }
            float dx = box.x - old->x, dy = box.y - old->y;
            bool jerk = abs(dx) + abs(dy) > 18;
            if (jerk && box.kind) {
                gust += clamp(dx, -120.f, 120.f);
                int st = scatterType(2);
                for (int i = 0; i < int(old->heights.size()); i++) {
                    auto &v = old->heights[i];
                    spill(old->x + i * old->pitch, old->y + 2, v * old->pitch * density() * .3f, dx * .45f,
                          0, st);
                    v *= .7f;
                }
                for (auto &s : old->stains) {
                    spill(old->x + s.x * old->w, old->y + s.y * old->h, s.m * .28f, 0, 0, st);
                    s.m *= .72f;
                }
            }
            if (old->roof && !box.roof) {
                flushRims(*old);
                old->litter.clear();
                int st = scatterType(2);
                for (int i = 0; i < int(old->heights.size()); i++)
                    spill(old->x + i * old->pitch, old->y + 2, old->heights[i] * old->pitch * density(),
                          (randf() - .5f) * 60, 0, st);
                for (auto &s : old->stains)
                    spill(old->x + s.x * old->w, old->y + s.y * old->h, s.m, 0, 0, st);
                old->heights.assign(old->heights.size(), 0.f);
                old->track.assign(old->track.size(), 0.f);
                old->stains.clear();
                old->active = false;
            }
            if (old->w == box.w) {
                fresh.push_back(move(*old));
                static_cast<Box &>(fresh.back()) = box;
            } else {
                fresh.emplace_back(box);
                auto &b = fresh.back();
                if (box.roof) {
                    b.stains = move(old->stains);
                    litter::resize(*old, b);
                    copy_n(old->rims, 2, b.rims);
                    for (int i = 0; i < int(old->heights.size()); i++)
                        deposit(b, b.x + b.w * (i + .5f) / old->heights.size(),
                                old->heights[i] * old->pitch * density());
                }
            }
            old->id.clear();
        }
        for (auto &b : shelves)
            if (!b.id.empty()) {
                flushRims(b);
                int st = scatterType(2);
                for (int i = 0; i < int(b.heights.size()); i++)
                    spill(b.x + i * b.pitch, b.y + 1, b.heights[i] * b.pitch * density(), 0, 0, st);
                for (auto &s : b.stains)
                    spill(b.x + s.x * b.w, b.y + s.y * b.h, s.m, 0, 0, st);
            }
        shelves.swap(fresh);
        index();
        refreshOcclusion();
    }
    void refreshOcclusion() {
        for (auto &b : shelves) {
            fill(b.visible.begin(), b.visible.end(), 1);
            for (auto &cover : shelves) {
                if (&cover == &b)
                    break;
                if (cover.kind != 2)
                    continue;
                if (b.kind == 0) {
                    if (b.y < cover.y || b.y - cfg[Height] >= cover.y + cover.h)
                        continue;
                    for (int i = 0; i < int(b.visible.size()); i++) {
                        float x = b.x + (i + .5f) * b.pitch;
                        float top = b.y - b.heights[i];
                        if (x >= cover.x && x < cover.x + cover.w && cover.y + cover.h > top)
                            b.visible[i] = 0;
                    }
                    continue;
                }
                if (b.y + (b.kind == 1 ? b.h : 0) < cover.y || b.y >= cover.y + cover.h)
                    continue;
                for (int i = 0; i < int(b.visible.size()); i++) {
                    float x = b.x + (i + .5f) * b.pitch;
                    if (x >= cover.x && x < cover.x + cover.w)
                        b.visible[i] = 0;
                }
            }
        }
    }
    void settle(float dt) {
        settleFlip = !settleFlip;
        for (auto &b : shelves) {
            if (!b.active && b.stains.empty())
                continue;
            bool isRain = cfg[Season] == Rain;
            float cap = (b.kind == 1 ? min(cfg[Height] * 1.f, b.w * .35f) : cfg[Height]);
            float melt = (isRain ? .0025f : cfg[Season] == Winter ? .006f : .0015f) * cfg[Melt] * dt;
            for (auto &s : b.stains)
                s.m -= melt * 8;
            erase_if(b.stains, [](auto &s) { return s.m <= 0; });
            auto &h = b.heights;
            const int n = int(h.size());
            b.active = false;

            const float trackFade = dt * (isRain ? .65f : .045f);
            for (int i = 0; i < n; i++) {
                h[i] = max(0.f, h[i] - melt);
                if (b.track[i] > 0)
                    b.track[i] = max(0.f, b.track[i] - trackFade);
            }
            if (isRain) {
                water::settle(
                    b, *this, density(), dt, settleFlip,
                    [&](float x, float y, float m, float vx, float vy) { spill(x, y, m, vx, vy, 4); });
                continue;
            }
            const float limit = b.pitch * (.33f + .004f * cfg[Stick]);
            const float flowK = .31f;
            for (int step = 1; step < n; step++) {
                int i = settleFlip ? n - step : step;
                float diff = h[i] - h[i - 1];
                float flow = copysignf(max(0.f, abs(diff) - limit) * flowK, diff);
                h[i] -= flow;
                h[i - 1] += flow;
            }
            const float edgeRate = 25.f * dt;
            const float edgeMin = 5.f;
            const float edgeKeep = 3.f;
            for (int i = 0; i < n; i++) {
                float &v = h[i];
                if (v > cap) {
                    if (b.kind)
                        spill(b.x + i * b.pitch, b.y + 2, (v - cap) * b.pitch * density(),
                              (randf() - .5f) * 50, 0, scatterType(2));
                    v = cap;
                }
                if (b.kind && (i == 0 || i + 1 == n) && v > edgeMin) {
                    float drop = min(v - edgeKeep, edgeRate);
                    v -= drop;
                    float vx = i ? 24.f : -24.f, vy = 0;
                    spill(i ? b.x + b.w + 1 : b.x - 1, b.y, drop * b.pitch * density(), vx, vy,
                          scatterType(2));
                }
                b.active |= v > 0;
            }
        }
    }
    void stepParticles(float dt) {
        weather(dt);
        int season = cfg[Season];
        float gainScale = cfg[Gain] * .01f;
        for (auto &p : airborne) {
            float prev = p.y;
            fall(p, dt);
            if (season == Fireflies)
                continue;
            if (auto b = landing(p.x, prev, p.y)) {
                auto &profile = profiles[season];
                float m = (profile.massBase + profile.massDepth * p.z) * gainScale;
                if (m > 0) {
                    deposit(*b, p.x, m);
                    if (botanical(season))
                        litter::land(*b, p.x, p);
                }
                if (season == Rain)
                    rainSplash(p.x, b->top(p.x), p.z);
                p = make(false);
            } else if (p.y > area.bottom) {
                if (season == Rain && randf() < .25f && marks.size() < 90)
                    addMark(p.x, float(area.bottom - 2), 6.f + p.z * 8.f, .30f, .72f, .89f, 1.f);
                p = make(false);
            }
        }
        stepSecondary(dt);
    }
    void stepSecondary(float dt) {
        for (auto &p : dust) {
            float prev = p.y;
            p.age += dt;
            if (p.type == 4) {
                bool realDrop = p.aux > .5f;
                p.vy += dt * cfg[Gravity] * (realDrop ? 10.5f : 16.f);
                p.vx *= max(0.f, 1 - dt * (realDrop ? .45f : .9f));
                p.x += p.vx * dt;
                p.y += p.vy * dt;
                p.x = clamp(p.x, float(area.left), area.right - 1.f);
                if (!realDrop) {
                    if (p.age > .38f || p.y > area.bottom || (p.vy > 0 && landing(p.x, prev, p.y)))
                        p.mass = 0;
                } else {
                    if (p.vy > 0)
                        if (auto b = landing(p.x, prev, p.y)) {
                            deposit(*b, p.x, p.mass);
                            if (p.mass > 1.2f && marks.size() < 92)
                                addMark(p.x, b->y - b->heights[b->cell(p.x)], 5.f + min(8.f, p.mass * .5f),
                                        .30f, .76f, .91f, 1.f);
                            p.mass = 0;
                        }
                    if (p.mass > 0 && (p.y > area.bottom || p.age > 6.f)) {
                        for (auto &b : shelves)
                            if (!b.kind && p.x >= b.x && p.x < b.x + b.w) {
                                deposit(b, p.x, p.mass);
                                break;
                            }
                        p.mass = 0;
                    }
                }
                continue;
            }
            if (p.type == 5) {
                p.vy += dt * cfg[Gravity] * 1.9f;
                p.vx = p.vx * max(0.f, 1 - dt * 2.6f) + (wind * .2f + 26.f * sinf(p.phase * 2.f)) * dt;
                p.phase += dt * (p.vx * .05f + 2.6f);
            } else {
                float grav = p.type == 0 ? 2.4f : p.type == 3 ? 7.8f : 6.f;
                float drag = p.type == 0 ? 2.1f : p.type == 3 ? .42f : .66f;
                p.vy += dt * cfg[Gravity] * grav;
                p.vx *= max(0.f, 1 - dt * drag);
                if (p.type == 0)
                    p.vx += wind * dt * .35f;
                p.phase += dt * (p.vx * .06f + (p.type == 3 ? 3.2f : 1.1f));
            }
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.x = clamp(p.x, float(area.left), area.right - 1.f);
            if (p.vy > 0)
                if (auto b = landing(p.x, prev, p.y)) {
                    deposit(*b, p.x, p.mass);
                    if (p.type == 5)
                        litter::land(*b, p.x, p);
                    p.mass = 0;
                }
            if (p.y > area.bottom || p.age > 12) {
                for (auto &b : shelves)
                    if (!b.kind && p.x >= b.x && p.x < b.x + b.w) {
                        deposit(b, p.x, p.mass);
                        break;
                    }
                p.mass = 0;
            }
        }
        erase_if(dust, [](auto &p) { return p.mass <= 0; });
        for (auto &m : marks)
            m.age += dt;
        erase_if(marks, [](auto &m) { return m.age >= m.life; });
    }
    void drawMarks(Renderer &r) {
        bool isRain = cfg[Season] == Rain;
        for (auto &m : marks) {
            float t = clamp(m.age / m.life, 0.f, 1.f);
            float ease = 1.f - (1.f - t) * (1.f - t);
            float rad = m.r * (.55f + 1.05f * ease);
            float alpha = (isRain ? .83f : .58f) * (1.f - t) * (1.f - t);
            float thick = max(.045f, (isRain ? .12f : .18f) * (1.f - t * .7f));
            r.add(m.x, m.y, rad, rad * (isRain ? .36f : .68f), sprites::Ripple, alpha, 0, 0, m.red, m.green,
                  m.blue, thick);
        }
    }
    void drifts(Renderer &r) {
        int season = cfg[Season];
        if (season == Fireflies)
            return;
        float shR = season == Rain ? .04f : season == Autumn ? .18f : season == Sakura ? .18f : .06f;
        float shG = season == Rain ? .10f : season == Autumn ? .10f : season == Sakura ? .10f : .10f;
        float shB = season == Rain ? .18f : season == Autumn ? .06f : season == Sakura ? .14f : .18f;
        for (auto &b : shelves)
            if (b.active && b.roof) {
                if (season == Rain)
                    water::drawRims(b, r);
                auto &h = b.heights;
                int n = int(h.size());
                for (int i = 0; i < n; i++) {
                    if (!b.visible[i])
                        continue;
                    if (botanical(season)) {
                        litter::draw(b, i, cfg, r);
                        if (h[i] < 4.f)
                            continue;
                    }
                    if (b.kind && h[i] > 2.f)
                        r.add(b.x + (i + .5f) * b.pitch, b.y + 1.5f, b.pitch * .52f, 2.4f, sprites::Oval,
                              .20f, 0, 0, shR, shG, shB);
                    float left = i == 0 ? (b.kind ? h[i] * .28f : h[i]) : (h[i - 1] + h[i]) * .5f;
                    float right = i + 1 == n ? (b.kind ? h[i] * .28f : h[i]) : (h[i + 1] + h[i]) * .5f;
                    if (b.kind && i > 0 && !b.visible[i - 1])
                        left = h[i] * .4f;
                    if (b.kind && i + 1 < n && !b.visible[i + 1])
                        right = h[i] * .4f;
                    if (botanical(season)) {
                        left = max(0.f, left - 2);
                        right = max(0.f, right - 2);
                    }
                    float height = max(left, right);
                    if (height < .1f)
                        continue;
                    float sparkSeed = float(i & 7) * 1.37f + (b.kind ? 11.f : 0.f);
                    r.add(b.x + (i + .5f) * b.pitch, b.y - height * .5f, b.pitch * .5f, height * .5f + 1,
                          sprites::Layer, .98f, sparkSeed, b.y * .1f, left, right, b.y - r.y, b.track[i]);
                }
            }
    }
};
