#pragma once
#include "physics/CollisionSystem.h"
namespace litter {
// Heights own the mass. Each cell keeps up to three individual silhouettes on the exposed layer.
inline void land(Shelf &b, float x, const Particle &f) {
    if (b.litter.empty())
        b.litter.resize(b.heights.size());
    auto &cell = b.litter[b.cell(x)];
    auto &pose = cell.items[cell.next];
    pose = {f.aux, f.phase, f.z, (x - b.x) / b.pitch - b.cell(x)};
    cell.next = (cell.next + 1) % 3;
    cell.count = min(3, cell.count + 1);
}
inline void resize(const Shelf &old, Shelf &b) {
    if (old.litter.empty())
        return;
    b.litter.resize(b.heights.size());
    for (size_t i = 0; i < old.litter.size(); ++i)
        if (old.litter[i].count)
            b.litter[i * b.litter.size() / old.litter.size()] = old.litter[i];
}
inline void draw(const Shelf &b, int i, const Settings &cfg, Renderer &r) {
    if (b.litter.empty() || b.heights[i] < .04f)
        return;
    auto &cell = b.litter[i];
    const int id = cfg.val[Season];
    int count = min(cell.count, 1 + int(b.heights[i] / 2.2f));
    for (int n = count - 1; n >= 0; --n) {
        auto &p = cell.items[(cell.next + 2 - n) % 3];
        float x = b.x + (i + p.offset) * b.pitch;
        float y = b.y - b.heights[i] + n * 1.7f;
        float radius = (id == Autumn   ? 7 + p.depth * 8
                        : id == Sakura ? 5 + p.depth * 6.5f
                                       : 6 + p.depth * 5) *
                       cfg.val[Size] * .01f;
        float alpha = clamp(b.heights[i] * 2.5f, 0.f, 1.f) * (.97f - n * .15f);
        float angle = sinf(p.phase) * .49f + (p.phase > 3.14f ? 3.14159f : 0.f);
        float red, green, blue;
        seasonColor(cfg, id, p.tint, red, green, blue);
        if (cfg.val[Quality] > 1 && n == 0)
            r.add(x + 1, y + 1, radius * .83f, radius * .24f, sprites::Oval, .18f * alpha, 0, 0, .07, .04,
                  .09);
        if (id == Dandelion)
            r.add(x, y - 1, radius, radius * .69f, sprites::Seed, .76f * alpha, angle + 1.57f, p.phase);
        else
            r.add(x, y - 1, radius, radius * .77f, id == Autumn ? sprites::Leaf : sprites::Petal, alpha,
                  angle, id == Autumn ? fmodf(p.phase * .41f, 1.f) : p.tint, red, green, blue,
                  .48f + .45f * p.depth);
    }
}
} // namespace litter
