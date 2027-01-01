#pragma once
#include "physics/CollisionSystem.h"
namespace water {
// All quantities entering a rim are mass, not column heights. Only a detached drop leaves this buffer.
template <class Emit> void discharge(Shelf &b, Emit emit) {
    for (int side = 0; side < 2; ++side) {
        auto &edge = b.rims[side];
        if (edge.mass > 0)
            emit(side ? b.x + b.w + 1 : b.x - 1, b.y, edge.mass);
        edge = {};
    }
}
template <class Emit>
void settle(Shelf &b, WeatherSystem &weather, float density, float dt, bool reverse, Emit emit) {
    auto &h = b.heights;
    int n = int(h.size());
    float maxDepth = weather.cfg[PoolDepth] * (b.kind == 1 ? .64f : 1.f);
    // Local diffusion uses opposite sweeps to avoid bias towards either end.
    for (int pass = 0; pass < 3; pass++) {
        for (int step = 1; step < n; ++step) {
            int j = (reverse != (pass == 1)) ? step : n - step;
            float q = (h[j] - h[j - 1]) * .43f;
            h[j] -= q;
            h[j - 1] += q;
        }
    }
    for (int i = 0; i < n; ++i) {
        float amount = max(0.f, h[i] - maxDepth);
        h[i] -= amount;
        if (b.kind) {
            if (i == 0 || i == n - 1) {
                float edgeFlow = min(max(0.f, h[i] - 1.25f), dt * (3 + h[i] * 1.4f));
                h[i] -= edgeFlow;
                amount += edgeFlow;
            }
            b.rims[2 * i >= n].mass += amount * b.pitch * density;
        }
        b.active |= h[i] > .0001f;
    }
    for (int side = 0; side < 2; side++) {
        auto &rim = b.rims[side];
        if (rim.mass <= 0)
            continue;
        b.active = true;
        rim.age += dt;
        if (!rim.threshold)
            rim.threshold = 4.f + weather.randf() * 8.f;
        if (rim.age < .06f || (rim.mass < rim.threshold && rim.age < .55f))
            continue;
        float portion = min(rim.mass, max(rim.threshold, rim.mass * .70f));
        float sign = side ? 1.f : -1.f;
        emit(side ? b.x + b.w + 1 : b.x - 1, b.y + 2, portion, sign * (6 + weather.randf() * 14),
             15 + weather.randf() * 35);
        rim.mass -= portion;
        rim.age = 0;
        rim.threshold = 0;
    }
}
inline void drawRims(const Shelf &b, Renderer &r) {
    for (int side = 0; side < 2; side++) {
        auto &rim = b.rims[side];
        if (!b.visible[side ? b.visible.size() - 1 : 0] || rim.mass < .05f)
            continue;
        float size = clamp(sqrtf(rim.mass) * .95f, 1.f, 4.f);
        float x = side ? b.x + b.w : b.x;
        float y = b.y + size * .48f;
        r.add(x, y, size, size * 1.38f, sprites::Oval, .68f, 0, 0, .41f, .75f, .95f);
        r.add(x - size * .26f, y - size * .35f, size * .38f, size * .55f, sprites::Oval, .8f, 0, 0, .90f,
              .99f, 1.f);
    }
}
} // namespace water
