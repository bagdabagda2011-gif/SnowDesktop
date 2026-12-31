#pragma once
#include "Preferences.h"
constexpr UINT trayMessage = WM_APP + 3;
struct TrayManager {
    NOTIFYICONDATA n{};
    HICON icon{};
    void init(HWND h) {
        BYTE mask[128]{};
        DWORD pixels[1024]{};
        for (int y = 0; y < 32; y++)
            for (int x = 0; x < 32; x++) {
                float a = x - 15.5f, b = y - 15.5f, d = hypotf(a, b);
                if (d < 15.7f) {
                    float t = abs(remainderf(atan2f(a, b), 1.04719755f));
                    float u = d * cosf(t), v = d * sinf(t);
                    pixels[y * 32 + x] = d < 12 && (v < 1 || (u > 4 && u < 9 && abs(u - v - 5) < 1.3))
                                             ? 0xffffffff
                                             : 0xff227bbb;
                }
            }
        icon = CreateIcon(GetModuleHandle(nullptr), 32, 32, 1, 32, mask, (BYTE *)pixels);
        n.cbSize = sizeof n;
        n.hWnd = h;
        n.uID = 1;
        n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        n.uCallbackMessage = trayMessage;
        n.hIcon = icon;
        wcscpy_s(n.szTip, L"SnowDesktop");
        install();
    }
    void install() { Shell_NotifyIcon(NIM_ADD, &n); }
    int menu(bool paused, Settings &cfg) {
        auto m = CreatePopupMenu();
        AppendMenu(m, 0, 1, L"Настройки…");
        AppendMenu(m, 0, 2, paused ? L"Возобновить" : L"Пауза");
        AppendMenu(m, 0, 3, L"Очистить весь снег");
        AppendMenu(m, 0, 4, cfg[Mode] ? L"Только рабочий стол" : L"Поверх окон");
        AppendMenu(m, cfg[Interact] ? MF_CHECKED : 0, 5, L"Интерактивный режим");
        AppendMenu(m, MF_SEPARATOR, 0, nullptr);
        AppendMenu(m, 0, 6, L"Выход");
        POINT p;
        GetCursorPos(&p);
        SetForegroundWindow(n.hWnd);
        int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, n.hWnd, nullptr);
        DestroyMenu(m);
        PostMessage(n.hWnd, WM_NULL, 0, 0);
        return id;
    }
    ~TrayManager() {
        if (n.hWnd)
            Shell_NotifyIcon(NIM_DELETE, &n);
        if (icon)
            DestroyIcon(icon);
    }
};
