#pragma once
#include "CollisionSystem.h"
struct SnowAccumulation : CollisionSystem {
    using CollisionSystem::CollisionSystem;
    float density() const { return cfg.val[Density] * .01f; }
    void spill(float x, float y, float m, float vx = 0, float vy = 0) {
        if (m <= 0)
            return;
        if (dust.size() >= 2048) {
            dust[rng() % dust.size()].mass += m;
            return;
        }
        dust.push_back({x, y, vx, vy, 0, 0, m, 0, 2});
    }
    void deposit(Shelf &b, float x, float m) {
        int i = b.cell(x);
        b.heights[i] += m / (b.pitch * density());
        b.active = true;
    }
    void sync(const vector<Box> &boxes) {
        vector<Shelf> fresh;
        fresh.reserve(boxes.size());
        for (auto &box : boxes) {
            auto old = find_if(shelves.begin(), shelves.end(), [&](auto &b) { return b.id == box.id; });
            if (old == shelves.end()) {
                fresh.emplace_back(box);
                continue;
            }
            float dx = box.x - old->x, dy = box.y - old->y;
            bool jerk = abs(dx) + abs(dy) > 35;
            if (jerk && box.kind) {
                gust += clamp(dx, -120.f, 120.f);
                for (int i = 0; i < int(old->heights.size()); i++) {
                    auto &v = old->heights[i];
                    spill(old->x + i * old->pitch, old->y + 2, v * old->pitch * density() * .3f, dx * .45f);
                    v *= .7f;
                }
                for (auto &s : old->stains) {
                    spill(old->x + s.x * old->w, old->y + s.y * old->h, s.m * .28f);
                    s.m *= .72f;
                }
            }
            if (old->w == box.w) {
                fresh.push_back(move(*old));
                static_cast<Box &>(fresh.back()) = box;
            } else {
                fresh.emplace_back(box);
                auto &b = fresh.back();
                b.stains = move(old->stains);
                for (int i = 0; i < int(old->heights.size()); i++)
                    deposit(b, b.x + b.w * (i + .5f) / old->heights.size(),
                            old->heights[i] * old->pitch * density());
            }
            old->id.clear();
        }
        for (auto &b : shelves)
            if (!b.id.empty()) {
                for (int i = 0; i < int(b.heights.size()); i++)
                    spill(b.x + i * b.pitch, b.y + 1, b.heights[i] * b.pitch * density());
                for (auto &s : b.stains)
                    spill(b.x + s.x * b.w, b.y + s.y * b.h, s.m);
            }
        shelves.swap(fresh);
        index();
        for (auto &b : shelves) {
            fill(b.visible.begin(), b.visible.end(), 1);
            for (auto &cover : shelves) {
                if (&cover == &b)
                    break;
                if (cover.kind != 2 || b.y + (b.kind == 1 ? b.h : 0) < cover.y || b.y >= cover.y + cover.h)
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
        for (auto &b : shelves) {
            if (!b.active && b.stains.empty())
                continue;
            float cap = b.kind == 1 ? min(cfg[Height] * 1.f, b.w * .35f) : cfg[Height];
            float melt = cfg[Melt] * .006f * dt;
            for (auto &s : b.stains)
                s.m -= melt * 8;
            erase_if(b.stains, [](auto &s) { return s.m <= 0; });
            auto &h = b.heights;
            b.active = false;
            for (int i = 0; i < int(h.size()); i++) {
                float &v = h[i];
                v = max(0.f, v - melt);
                if (i) {
                    float diff = v - h[i - 1], limit = b.pitch * (.33f + .004f * cfg[Stick]);
                    float flow = copysignf(max(0.f, abs(diff) - limit) * .31f, diff);
                    v -= flow;
                    h[i - 1] += flow;
                }
                if (v > cap) {
                    if (b.kind)
                        spill(b.x + i * b.pitch, b.y + 2, (v - cap) * b.pitch * density(),
                              (randf() - .5f) * 50);
                    v = cap;
                }
                if (b.kind && (i == 0 || i + 1 == h.size()) && v > 5) {
                    float drop = min(v - 3, 2.5f);
                    v -= drop;
                    spill(i ? b.x + b.w + 1 : b.x - 1, b.y, drop * b.pitch * density(), i ? 24 : -24);
                }
                b.active |= v > 0;
            }
        }
    }
    void snowfall(float dt) {
        weather(dt);
        for (auto &p : snow) {
            float prev = p.y;
            fall(p, dt);
            if (auto b = landing(p.x, prev, p.y)) {
                deposit(*b, p.x, (4 + p.z * 15) * cfg[Gain] * .01f);
                p = make(false);
            } else if (p.y > area.bottom)
                p = make(false);
        }
        for (auto &p : dust) {
            float prev = p.y;
            p.age += dt;
            p.vy += dt * cfg[Gravity] * 6;
            p.vx *= 1 - dt * .66f;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.x = clamp(p.x, float(area.left), area.right - 1.f);
            if (p.vy > 0)
                if (auto b = landing(p.x, prev, p.y)) {
                    deposit(*b, p.x, p.mass);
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
    }
    void drifts(Renderer &r) {
        for (auto &b : shelves)
            if (b.active) {
                auto &h = b.heights;
                int n = h.size();
                for (int i = 0; i < n; i++) {
                    if (!b.visible[i])
                        continue;
                    float left = (h[max(0, i - 1)] + h[i]) * .5f,
                          right = (h[min(i + 1, n - 1)] + h[i]) * .5f;
                    float height = max(left, right);
                    if (height < .1f)
                        continue;
                    r.add(b.x + (i + .5f) * b.pitch, b.y - height * .5f, b.pitch * .5f, height * .5f + 1, 3,
                          .98f, 0, 0, left, right, b.y - r.y);
                }
            }
    }
};
