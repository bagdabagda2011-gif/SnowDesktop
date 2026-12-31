#pragma once
#include "SnowballPhysics.h"
struct SnowmanSystem : SnowballPhysics {
    using SnowballPhysics::SnowballPhysics;
    void assemble() {
        for (auto &b : balls)
            b.level = b.grounded ? 1 : 0;
        for (int level = 1; level <= 2; level++)
            for (auto &lower : balls) {
                if (lower.level != level || abs(lower.vx) > 45 ||
                    &lower == (held < 0 ? nullptr : &balls[held]))
                    continue;
                float R = radius(lower);
                for (auto &upper : balls) {
                    if (upper.level || upper.m >= lower.m || abs(upper.x - lower.x) > R * .46f ||
                        upper.y >= lower.y || abs(upper.vy) > 220 || abs(upper.vx) > 90 ||
                        &upper == (held < 0 ? nullptr : &balls[held]))
                        continue;
                    float r = radius(upper);
                    if (abs(lower.y - upper.y - R - r) > max(5.f, R * .2f))
                        continue;
                    upper.level = level + 1;
                    upper.x += (lower.x - upper.x) * .35f;
                    upper.y = lower.y - (R + r) * .93f;
                    upper.vx = lower.vx;
                    upper.vy = 0;
                    upper.angle *= .88f;
                    break;
                }
            }
    }
    void decorate(Renderer &out, float lead) {
        if (!cfg[Decor])
            return;
        auto dot = [&](float x, float y, float rx, float ry, float red, float green, float blue) {
            out.add(x, y, rx, ry, 6, 1, 0, 0, red, green, blue);
        };
        for (auto &b : balls)
            if (b.level == 3) {
                float r = radius(b), x = b.x + b.vx * lead, y = b.y + b.vy * lead;
                float sway = sin(time * 3) * r * .04f + b.vx * .015f;
                for (int sign : {-1, 1}) {
                    dot(x + sign * .36f * r, y - r * .2f, .135f * r, .15f * r, .065, .095, .13);
                    for (int i = 0; i < 18; i++) {
                        float u = i / 17.f;
                        dot(x + sign * r * (1.1f + 1.48f * u), y + (2.18f - u) * r + sway * u, .13f * r,
                            .11f * r, .29, .15, .09);
                        if (i > 9)
                            dot(x + sign * r * (1.96f + .12f * u), y + (2.4f - u * 1.42f) * r + sway,
                                .092f * r, .12f * r, .25, .13, .08);
                    }
                }
                for (int i = 0; i < 14; i++)
                    dot(x + i * r * .06f, y + .09f * r + i * .012f * r, r * .18f * (1 - i * .06f),
                        r * .18f * (1 - i * .06f), 1, .39, .06);
                dot(x, y + .93f * r, r * 1.04f, r * .25f, .77, .09, .14);
                for (int i = 0; i < 12; i++)
                    dot(x - r * .58f + sway * i * .17f, y + r * (1 + i * .095f), r * .19f, r * .2f, .88,
                        .13, .15);
                bool hat = cfg[Decor] == 1;
                float c = hat ? .095f : .38f;
                for (int i = 0; i < 12; i++)
                    dot(x + sway * i * .09f, y - r * (.77f + .073f * i),
                        r * (hat ? .78f : .91f - i * .025f), r * .18f, c, c + .055f, c + .12f);
                dot(x, y - r * .8f, r * (hat ? 1.16f : .97f), .17f * r, c, c + .05f, c + .13f);
            }
    }
};
