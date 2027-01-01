#pragma once
#include "physics/ParticleSystem.h"
// Sweep a disk along the entire segment. A rounded rectangle is the union
// of two extended strips and four corner disks (Minkowski sum).
inline bool sweepDisk(float x, float y, float endX, float endY, float r, const Box &box, float top) {
    const float dx = endX - x, dy = endY - y, right = box.x + box.w, bottom = box.y + box.h;
    if (max(y, endY) < top - r || min(y, endY) > bottom + r)
        return false;
    auto strip = [&](float x0, float y0, float x1, float y1) {
        float entry = 0, exit = 1;
        auto axis = [&](float p, float v, float lo, float hi) {
            if (abs(v) < 1e-7f)
                return p >= lo && p <= hi;
            float a = (lo - p) / v, b = (hi - p) / v;
            entry = max(entry, min(a, b));
            exit = min(exit, max(a, b));
            return entry <= exit;
        };
        return axis(x, dx, x0, x1) && axis(y, dy, y0, y1);
    };
    if (strip(box.x - r, top, right + r, bottom) || strip(box.x, top - r, right, bottom + r))
        return true;
    float length2 = max(1e-12f, dx * dx + dy * dy);
    for (float a : {box.x, right})
        for (float b : {top, bottom}) {
            float t = clamp(((a - x) * dx + (b - y) * dy) / length2, 0.f, 1.f);
            float u = x + dx * t - a, v = y + dy * t - b;
            if (u * u + v * v <= r * r)
                return true;
        }
    return false;
}
struct Stain {
    float x, y, m, t, seed;
    int style = 0;
};
struct Mark {
    float x, y, r, age, life, red, green, blue;
};
struct Rim {
    float mass = 0, threshold = 0, age = 0;
};
struct RestingParticle {
    float tint, phase, depth, offset;
};
struct LitterCell {
    RestingParticle items[3]{};
    int next = 0, count = 0;
};
struct Shelf : Box {
    Rim rims[2]{};
    vector<LitterCell> litter;
    vector<float> heights;
    vector<float> track;
    vector<unsigned char> visible;
    vector<Stain> stains;
    bool active = false;
    float pitch = 4;
    Shelf(const Box &b) : Box(b) {
        int n = max(1, int(ceilf(w / 4)));
        pitch = w / n;
        heights.resize(n);
        track.resize(n);
        visible.resize(n, 1);
    }
    int cell(float X) const { return clamp(int((X - x) / pitch), 0, int(heights.size()) - 1); }
    float top(float X) const { return y - heights[cell(X)]; }
    bool contains(float X, float Y, float radius = 0) const {
        return X >= x - radius && X < x + w + radius && Y >= top(X) - radius && Y <= y + h + radius &&
               visible[cell(X)];
    }
};
struct CollisionSystem : ParticleSystem {
    using ParticleSystem::ParticleSystem;
    vector<Shelf> shelves;
    vector<vector<int>> bins;
    int bin(float x) const { return clamp(int((x - area.left) / 96), 0, int(bins.size()) - 1); }
    void index() {
        bins.assign(1 + (area.right - area.left) / 96, {});
        for (int i = 0; i < int(shelves.size()); i++) {
            auto &b = shelves[i];
            for (int j = bin(b.x); j <= bin(b.x + b.w); j++)
                bins[j].push_back(i);
        }
    }
    Shelf *landing(float x, float prev, float y) {
        if (bins.empty())
            return nullptr;
        Shelf *hit = nullptr;
        float best = 1e8;
        for (int i : bins[bin(x)]) {
            auto &b = shelves[i];
            if (!b.roof || x < b.x || x >= b.x + b.w || !b.visible[b.cell(x)])
                continue;
            float t = b.top(x);
            if (prev <= t + 1 && y >= t && t < best) {
                best = t;
                hit = &b;
            }
        }
        return hit;
    }
};
