#pragma once
#include "surfaces/SurfaceSystem.h"
struct SurfaceTools : SurfaceSystem {
    using SurfaceSystem::SurfaceSystem;
    // Visible material is selectable. The client's window rectangle is never a tool target.
    Shelf *at(float x, float y, float pad = 0, bool cleaning = false) {
        for (auto &b : shelves) {
            if (!b.roof || x < b.x - pad || x > b.x + b.w + pad)
                continue;
            int c = b.cell(x);
            if (!b.visible[c])
                continue;
            if (cleaning && b.kind == 1 && b.contains(x, y, pad) && (b.active || !b.stains.empty()))
                return &b;
            if (cleaning && b.kind == 2 && y <= b.y && y >= b.y - pad)
                for (auto &stain : b.stains)
                    if (abs(b.x + b.w * stain.x - x) <= sqrtf(stain.m) + pad)
                        return &b;
            if (b.heights[c] > .1f && y >= b.top(x) - pad && y <= b.y + (b.kind == 2 ? 0.f : pad))
                return &b;
        }
        return nullptr;
    }
    bool canSweep(float x, float y) { return cfg[Season] != Fireflies && at(x, y, 5) != nullptr; }

    float dig(float x, float y, float rad, float amount, bool scatter) {
        float gained = 0;
        for (auto &b : shelves) {
            if (!b.roof || x + rad < b.x || x - rad > b.x + b.w || y - rad > b.y)
                continue;
            for (int i = b.cell(x - rad); i <= b.cell(x + rad); i++) {
                float dx = b.x + (i + .5f) * b.pitch - x;
                float chord = sqrtf(max(0.f, rad * rad - dx * dx));
                float &h = b.heights[i];
                if (h <= 0 || !b.visible[i] || y + chord < b.y - h)
                    continue;
                float cut = clamp(y + chord - (b.y - h), 0.f, h) * amount;
                h -= cut;
                if (h < .04f && !b.litter.empty())
                    b.litter[i] = {};
                if (cut > .05f)
                    b.track[i] = min(1.f, b.track[i] + cut / max(2.f, h + cut) * 1.6f);
                float m = cut * b.pitch * density();
                gained += m;
                if (scatter && m > 0) {
                    if (cfg[Season] == Rain) {
                        int drops = amount > .75f ? 3 : 2;
                        float side = dx > 0 ? 1.f : -1.f;
                        for (int k = 0; k < drops; k++) {
                            float vx = side * (95.f + randf() * 145.f) + wind * .12f;
                            float vy = -120.f - randf() * (amount > .75f ? 190.f : 115.f);
                            spill(x + dx, b.y - h - 2.f, m / drops, vx, vy, 4);
                        }
                        if (marks.size() < 90 && randf() < .45f)
                            addMark(x + dx, b.y - h, 6.f + (amount > .75f ? 10.f : 5.f), .36f, .78f, .92f,
                                    1.f);
                    } else {
                        int type = scatterType((i & 3) == 0 ? 0 : (i & 3) == 3 ? 3 : 2);
                        spill(x + dx, b.y - h - 2, m, (dx > 0 ? 1 : -1) * (60 + randf() * 100),
                              -40 - randf() * 100, type);
                    }
                }
            }
        }
        return gained;
    }

    void clean(Shelf &b) {
        flushRims(b);
        b.litter.clear();
        int st = scatterType(3);
        for (auto &s : b.stains)
            spill(b.x + s.x * b.w, b.y + s.y * b.h, s.m, randf() * 120 - 60, -30, st);
        b.stains.clear();
        b.active = false;
        for (int i = 0; i < int(b.heights.size()); i++) {
            spill(b.x + i * b.pitch, b.y + 1, b.heights[i] * b.pitch * density(), randf() * 90 - 45, -20,
                  scatterType((i & 1) ? 2 : 0));
            b.heights[i] = 0;
            b.track[i] = 0;
        }
    }
};
