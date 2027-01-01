#pragma once
#include "seasons/Profiles.h"
#include <filesystem>
namespace fs = std::filesystem;
inline fs::path exePath() {
    wchar_t buf[32768]{};
    DWORD n = GetModuleFileName(nullptr, buf, 32768);
    if (!n || n >= 32768)
        throw E_FAIL;
    return buf;
}
inline fs::path folder() {
    wchar_t path[MAX_PATH]{};
    check(SHGetFolderPath(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path));
    if (!fs::path(path).is_absolute())
        throw E_FAIL;
    auto dir = fs::path(path) / L"SnowDesktop";
    error_code ec;
    fs::create_directories(dir, ec);
    if (ec)
        throw E_FAIL;
    return dir;
}
struct Field {
    int page;
    const wchar_t *label;
    int lo, hi;
    vector<wstring> options{};
};
inline Field fields[N] = {
    {0, L"Расположение", 0, 1, {L"На рабочем столе", L"Поверх окон"}},
    {0, L"Монитор", 0, 0, {L"Все мониторы"}},
    {0, L"Запускать вместе с Windows", 0, 1},
    {1,
     L"Погода",
     0,
     5,
     {L"Тихий зимний вечер", L"Новогодняя ночь", L"Сильный снегопад", L"Метель", L"Арктический шторм",
      L"Пользовательский"}},
    {1, L"Интенсивность, %", 0, 100},
    {1, L"Число частиц", 100, 6000},
    {1, L"Размер, %", 35, 230},
    {1, L"Скорость падения, %", 10, 300},
    {1, L"Направление ветра  ←   →", -100, 100},
    {1, L"Сила ветра", 0, 320},
    {1, L"Турбулентность", 0, 200},
    {2, L"Гравитация, %", 20, 240},
    {2, L"Плотность, %", 40, 200},
    {2, L"Липкость, %", 0, 100},
    {2, L"Высота сугробов, пикс.", 5, 350},
    {2, L"Накопление, %", 0, 500},
    {2, L"Таяние", 0, 100},
    {3, L"Сила броска, %", 10, 250},
    {3, L"Чувствительность мыши, %", 0, 200},
    {3, L"Интерактивный режим", 0, 1},
    {4, L"Снеговики", 0, 2, {L"Без украшений", L"Шарф и цилиндр", L"Шарф и ведро"}},
    {4, L"Детализация", 0, 2, {L"Экономная", L"Обычная", L"Высокая"}},
    {5, L"Предел FPS при движении", 15, 120},
    {5, L"На батарее до 20 FPS", 0, 1},
    {5, L"Пауза в полноэкранных играх", 0, 1},
    {5, L"Диагностика на экране", 0, 1},
    {6, L"Клавиша взаимодействия", 0, 2, {L"Shift", L"Alt", L"Shift + Alt"}},
    {6, L"Сбор и бросок", 0, 2, {L"Левая кнопка", L"Правая кнопка", L"Средняя кнопка"}},
    {6,
     L"Интерактивный режим",
     0,
     3,
     {L"Ctrl + Alt + S", L"Ctrl + Alt + N", L"Ctrl + Alt + F8", L"Отключено"}},
    {0, L"Накопление на крышах окон", 0, 1},
    {0, L"Сезон", 0, SeasonCount - 1, seasonNames()},
    {4, L"Доля кристаллов, %", 0, 100},
    {4, L"Размер брызг, %", 45, 180},
    {4, L"Палитра", 0, 2, {L"Смешанная", L"Золотая", L"Багряная"}},
    {4, L"Оттенок лепестков", 0, 2, {L"Сакура", L"Белая вишня", L"Персик"}},
    {2, L"Восходящие потоки, %", 0, 230},
    {4, L"Яркость свечения, %", 25, 160},
    {2, L"Частота вспышек, %", 25, 200},
    {2, L"Глубина лужи, пикс.", 2, 30},
    {5, L"Адаптивный FPS", 0, 1},
    {5, L"Постоянный предел FPS", 15, 120}};
inline void preset(Settings &s) {
    const int values[][7] = {{55, 610, 86, 68, -15, 17, 22},
                             {85, 850, 100, 100, 25, 38, 42},
                             {100, 2150, 120, 134, 15, 64, 62},
                             {100, 2600, 87, 160, -73, 188, 122},
                             {100, 4200, 91, 213, 94, 280, 188}};
    if (s[Weather] < 5)
        copy_n(values[s[Weather]], 7, s.val + Rate);
}

// Keep legacy [Snow]/p0..p30 as the last active values for older builds.
// Per-season keys only override the corresponding controls when present.
struct SeasonStore {
    Settings slots[SeasonCount];
    int selected = Winter;
    void capture(Settings &s) {
        for (int i = Weather; i <= Melt; i++)
            slots[selected][i] = s[i];
    }
    void select(Settings &s, int next) {
        capture(s);
        selected = s[Season] = clamp(next, 0, int(SeasonCount) - 1);
        for (int i = Weather; i <= Melt; i++)
            s[i] = slots[selected][i];
    }
    void sync(Settings &s, bool save, const fs::path &path) {
        auto field = [&](const wchar_t *section, int i, int &v) {
            wstring key = L"p" + to_wstring(i);
            if (save) {
                int stored = int(GetPrivateProfileInt(section, key.c_str(), INT_MAX, path.c_str()));
                if (stored != v &&
                    !WritePrivateProfileString(section, key.c_str(), to_wstring(v).c_str(), path.c_str()))
                    fprintf(stderr, "Settings write failed %lu\n", GetLastError());
            } else
                v = clamp(int(GetPrivateProfileInt(section, key.c_str(), v, path.c_str())), fields[i].lo,
                          fields[i].hi);
        };
        if (save)
            capture(s);
        for (int i = 0; i < N; i++)
            if (i != Startup)
                field(L"Snow", i, s[i]);
        selected = s[Season];
        for (int k = 0; k < SeasonCount; ++k) {
            if (!save) {
                slots[k] = Settings{};
                if (k == selected)
                    slots[k] = s;
            }
            auto key = L"Season" + to_wstring(k);
            for (int i = Weather; i <= Melt; i++)
                field(key.c_str(), i, slots[k][i]);
        }
        if (!save)
            for (int i = Weather; i <= Melt; i++)
                s[i] = slots[selected][i];
    }
    void config(Settings &s, bool save) { sync(s, save, folder() / L"settings.ini"); }
};
enum class RunEntry { missing, ours, other };
inline RunEntry readRunEntry(HKEY key, const wstring &cmd) {
    wchar_t buf[32768]{};
    DWORD size = sizeof buf, type = 0;
    auto status =
        RegQueryValueEx(key, L"SnowDesktop", nullptr, &type, reinterpret_cast<BYTE *>(buf), &size);
    if (status == ERROR_FILE_NOT_FOUND)
        return RunEntry::missing;
    if (status != ERROR_SUCCESS || type != REG_SZ || size != (cmd.size() + 1) * sizeof(wchar_t))
        return RunEntry::other;
    return !memcmp(buf, cmd.c_str(), size) ? RunEntry::ours : RunEntry::other;
}
inline bool updateRunEntry(HKEY key, const wstring &cmd, bool enabled) {
    auto state = readRunEntry(key, cmd);
    if (state == RunEntry::other)
        return false;
    if (enabled && state == RunEntry::missing)
        return RegSetValueEx(key, L"SnowDesktop", 0, REG_SZ, reinterpret_cast<const BYTE *>(cmd.c_str()),
                             DWORD((cmd.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    if (!enabled && state == RunEntry::ours)
        return RegDeleteValue(key, L"SnowDesktop") == ERROR_SUCCESS;
    return true;
}
inline void startup(Settings &s, bool write) {
    const wstring cmd = L"\"" + exePath().wstring() + L"\"";
    HKEY key{};
    bool ok = RegOpenKeyEx(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                           KEY_QUERY_VALUE | (write ? KEY_SET_VALUE : 0), &key) == ERROR_SUCCESS;
    if (ok) {
        if (write)
            ok = updateRunEntry(key, cmd, s[Startup] != 0);
        s[Startup] = readRunEntry(key, cmd) == RunEntry::ours;
        RegCloseKey(key);
    } else
        s[Startup] = 0;
    if (write && !ok)
        MessageBox(
            nullptr,
            L"Автозапуск не изменён. Проверьте права доступа и наличие записи другой копии SnowDesktop.",
            L"SnowDesktop", MB_ICONWARNING);
}
