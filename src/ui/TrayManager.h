#pragma once
#include "app/Preferences.h"
constexpr UINT trayMessage = WM_APP + 3;
struct TrayManager {
    NOTIFYICONDATA n{};
    HICON icon{};
    void init(HWND h) {
        icon = static_cast<HICON>(LoadImage(GetModuleHandle(nullptr), MAKEINTRESOURCE(101), IMAGE_ICON,
                                            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
                                            LR_DEFAULTCOLOR));
        if (!icon)
            throw E_FAIL;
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
        auto sub = CreatePopupMenu();
        for (int j = 0; j < int(fields[Season].options.size()); j++)
            AppendMenu(sub, j == cfg[Season] ? MF_CHECKED : 0, 10 + j, fields[Season].options[j].c_str());
        AppendMenu(m, 0, 1, L"Настройки…");
        AppendMenu(m, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), L"Сезон");
        AppendMenu(m, 0, 2, paused ? L"Возобновить" : L"Пауза");
        AppendMenu(m, 0, 3, cfg[Season] == Winter ? L"Очистить весь снег" : L"Очистить экран");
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
