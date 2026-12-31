#pragma once
#include "Settings.h"
#include <filesystem>
namespace fs = std::filesystem;
inline fs::path exePath() {
    wchar_t buf[32768];
    GetModuleFileName(nullptr, buf, 32768);
    return buf;
}
inline fs::path folder() {
    wchar_t path[MAX_PATH]{};
    SHGetFolderPath(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path);
    auto dir = fs::path(path) / L"SnowDesktop";
    error_code ec;
    fs::create_directories(dir, ec);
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
    {1, L"Число снежинок", 100, 6000},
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
    {5, L"Предел FPS", 15, 120},
    {5, L"Экономить заряд батареи", 0, 1},
    {5, L"Пауза в полноэкранных играх", 0, 1},
    {5, L"Диагностика на экране", 0, 1},
    {6, L"Клавиша взаимодействия", 0, 2, {L"Shift", L"Alt", L"Shift + Alt"}},
    {6, L"Сбор и бросок", 0, 2, {L"Левая кнопка", L"Правая кнопка", L"Средняя кнопка"}},
    {6,
     L"Интерактивный режим",
     0,
     3,
     {L"Ctrl + Alt + S", L"Ctrl + Alt + N", L"Ctrl + Alt + F8", L"Отключено"}}};
inline void preset(Settings &s) {
    const int values[][7] = {{55, 610, 86, 68, -15, 17, 22},
                             {85, 850, 100, 100, 25, 38, 42},
                             {100, 2150, 120, 134, 15, 64, 62},
                             {100, 2600, 87, 160, -73, 188, 122},
                             {100, 4200, 91, 213, 94, 280, 188}};
    if (s[Weather] < 5)
        copy_n(values[s[Weather]], 7, s.val + Rate);
}
inline void config(Settings &s, bool save) {
    auto file = folder() / L"settings.ini";
    for (int i = 0; i < N; i++) {
        if (i == Startup)
            continue;
        wstring key = L"p" + to_wstring(i);
        if (save)
            WritePrivateProfileString(L"Snow", key.c_str(), to_wstring(s[i]).c_str(), file.c_str());
        else
            s[i] = clamp(int(GetPrivateProfileInt(L"Snow", key.c_str(), s[i], file.c_str())), fields[i].lo,
                         fields[i].hi);
    }
}
inline void startup(Settings &s, bool write) {
    HKEY key{};
    if (RegOpenKeyEx(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0,
                     KEY_QUERY_VALUE | (write ? KEY_SET_VALUE : 0), &key) != ERROR_SUCCESS) {
        s[Startup] = 0;
        return;
    }
    wstring cmd = L"\"" + exePath().wstring() + L"\"";
    if (write) {
        if (s[Startup])
            RegSetValueEx(key, L"SnowDesktop", 0, REG_SZ, (BYTE *)cmd.c_str(), DWORD((cmd.size() + 1) * 2));
        else
            RegDeleteValue(key, L"SnowDesktop");
    }
    DWORD bytes = 0;
    s[Startup] = RegQueryValueEx(key, L"SnowDesktop", nullptr, nullptr, nullptr, &bytes) == ERROR_SUCCESS;
    RegCloseKey(key);
}
