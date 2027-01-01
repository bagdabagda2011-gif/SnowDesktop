#pragma once
#include "app/Settings.h"
// Persisted season IDs, in the same order as the tray and preferences.
enum SeasonId { Winter, Rain, Autumn, Sakura, Dandelion, Fireflies, SeasonCount };
struct SeasonProfile {
    const wchar_t *name;
    COLORREF accent;
    float ratio;
    int minimum, maximum;
    float massBase, massDepth;
    size_t population(int base) const {
        if (base <= 0)
            return 0;
        return clamp(int(base * ratio), minimum, maximum);
    }
};
inline constexpr SeasonProfile profiles[SeasonCount] = {
    {L"Зима · Снег", RGB(135, 211, 255), 1, 0, 6000, 4, 15},
    {L"Дождь", RGB(112, 219, 235), 1, 0, 4500, .81f, 1.44f},
    {L"Осень · Листья", RGB(255, 182, 105), .22f, 24, 700, 3.2f, 9},
    {L"Весна · Сакура", RGB(255, 182, 213), .35f, 32, 1200, 2.6f, 7.5f},
    {L"Лето · Одуванчики", RGB(215, 235, 173), .21f, 20, 500, 1.1f, 3},
    {L"Лето · Светлячки", RGB(226, 243, 130), .12f, 14, 220, 0, 0}};
inline bool botanical(int id) {
    return id == Autumn || id == Sakura || id == Dandelion;
}
inline vector<wstring> seasonNames() {
    vector<wstring> out;
    for (const auto &profile : profiles)
        out.emplace_back(profile.name);
    return out;
}
