#pragma once
#include "seasons/Winter.h"
#include "seasons/Rain.h"
#include "seasons/Autumn.h"
#include "seasons/Sakura.h"
#include "seasons/Dandelion.h"
#include "seasons/Fireflies.h"
struct Effect {
    decltype(&effects::Winter::spawn) spawn;
    decltype(&effects::Winter::integrate) integrate;
    decltype(&effects::Winter::draw) draw;
};
inline constexpr Effect effectsBySeason[] = {
    {effects::Winter::spawn, effects::Winter::integrate, effects::Winter::draw},
    {effects::Rain::spawn, effects::Rain::integrate, effects::Rain::draw},
    {effects::Autumn::spawn, effects::Autumn::integrate, effects::Autumn::draw},
    {effects::Sakura::spawn, effects::Sakura::integrate, effects::Sakura::draw},
    {effects::Dandelion::spawn, effects::Dandelion::integrate, effects::Dandelion::draw},
    {effects::Fireflies::spawn, effects::Fireflies::integrate, effects::Fireflies::draw}};
static_assert(size(effectsBySeason) == SeasonCount);
