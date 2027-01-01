#pragma once
#include <array>
#include "app/Preferences.h"
// Painting, mouse hit testing and menus share this view of the active settings.
struct SeasonPanel {
    int id;
    bool adaptive = false;
    // Keep the mode above its controls without renumbering existing INI keys.
    static const auto &rows() {
        static constexpr auto keys = [] {
            std::array<int, N> order{};
            int next = 0;
            order[next++] = AdaptiveFps;
            order[next++] = FixedFps;
            for (int i = 0; i < N; ++i)
                if (i != AdaptiveFps && i != FixedFps)
                    order[next++] = i;
            return order;
        }();
        return keys;
    }
    bool visible(int key) const {
        switch (key) {
        case FixedFps:
            return !adaptive;
        case Fps:
        case Battery:
            return adaptive;
        case Throw:
        case Stick:
        case Decor:
        case CrystalShare:
            return id == Winter;
        case PoolDepth:
        case DropSize:
            return id == Rain;
        case LeafPalette:
            return id == Autumn;
        case PetalTint:
            return id == Sakura;
        case Lift:
            return id == Dandelion;
        case PulseRate:
        case Glow:
            return id == Fireflies;
        case Height:
            return id != Rain && id != Fireflies;
        case Gravity:
        case Density:
        case Gain:
        case Melt:
        case Button:
        case WindowRoofs:
        case Mod:
            return id != Fireflies;
        default:
            return true;
        }
    }
    const wchar_t *label(int key) const {
        switch (key) {
        case WindowRoofs:
            return L"Накопление на окнах";
        case Weather:
            return L"Профиль погоды";
        case CrystalShare:
            return L"Кристаллы в среднем плане, %";
        case Speed:
            return L"Скорость движения, %";
        case Height:
            if (id != Winter)
                return L"Толщина слоя, пикс.";
            break;
        case Melt:
            if (id != Winter)
                return id == Rain ? L"Испарение" : L"Исчезновение слоя";
            break;
        case Button:
            if (id != Winter)
                return L"Разбрасывание";
            break;
        case Density:
            if (id == Rain)
                return L"Плотность воды, %";
            break;
        }
        return fields[key].label;
    }
    const vector<wstring> &options(int key) const {
        static const vector<wstring> presets[SeasonCount] = {
            fields[Weather].options,
            {L"Морось", L"Дождь", L"Ливень", L"Косой дождь", L"Шквал", L"Пользовательский"},
            {L"Штиль", L"Листопад", L"Золотая осень", L"Порывы", L"Вихрь", L"Пользовательский"},
            {L"Первые цветы", L"Цветение", L"Розовый сад", L"Весенний ветер", L"Вихрь лепестков",
             L"Пользовательский"},
            {L"Лёгкий пух", L"Летний луг", L"Белое облако", L"Ветер в поле", L"Вихрь", L"Пользовательский"},
            {L"Сумерки", L"Тёплая ночь", L"Поляна", L"Танец огней", L"Фестиваль", L"Пользовательский"}};
        return key == Weather ? presets[id] : fields[key].options;
    }
    const wchar_t *help() const {
        static constexpr const wchar_t *hints[] = {
            L"Скатайте ком в сугробе и отпустите кнопку во время взмаха.",
            L"Проведите по луже, чтобы поднять брызги и пустить круги.",
            L"Проведите по опавшим листьям, чтобы поднять их в воздух.",
            L"Взмах мыши подхватывает лепестки с поверхности.",
            L"Проведите по слою пуха. Потоки воздуха подхватят семена.",
            L"Ведите мышью мимо огоньков, чтобы они разлетелись."};
        return hints[id];
    }
};
