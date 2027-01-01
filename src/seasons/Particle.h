#pragma once
#include "seasons/Profiles.h"
#include "physics/WeatherSystem.h"
#include "graphics/Renderer.h"
struct Particle {
    float x, y, vx, vy, z, phase, mass, age;
    int type;
    float aux = 0;
};
inline void seasonColor(const Settings &cfg, int season, float seed, float &red, float &green,
                        float &blue) {
    if (season == Autumn) {
        if (cfg.val[LeafPalette] == 1)
            seed = .26f + seed * .48f;
        if (cfg.val[LeafPalette] == 2)
            seed *= .39f;
        if (seed < .25f) {
            red = .85f;
            green = .22f;
            blue = .10f;
        } else if (seed < .50f) {
            red = .95f;
            green = .46f;
            blue = .10f;
        } else if (seed < .75f) {
            red = .96f;
            green = .72f;
            blue = .18f;
        } else {
            red = .66f;
            green = .26f;
            blue = .09f;
        }
    } else if (season == Sakura) {
        red = .99f - seed * .05f;
        green = .80f - seed * .22f;
        blue = .87f - seed * .14f;
        if (cfg.val[PetalTint] == 1) {
            green = .91f - .04f * seed;
            blue = .98f;
        }
        if (cfg.val[PetalTint] == 2) {
            green = .65f + .15f * seed;
            blue = .42f + .08f * seed;
        }
    } else if (season == Fireflies) {
        if (seed < .50f) {
            red = .80f;
            green = 1.00f;
            blue = .36f;
        } else if (seed < .80f) {
            red = 1.00f;
            green = .84f;
            blue = .28f;
        } else {
            red = .52f;
            green = 1.00f;
            blue = .62f;
        }
    } else {
        red = .97f;
        green = .96f;
        blue = .90f;
    }
}
