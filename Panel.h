#pragma once
#include "TrayManager.h"
#include <windowsx.h>
struct Panel {
    HWND h{}, hud{};
    Settings &cfg;
    int page = 0, drag = -1;
    float scale = 1;
    wstring stats;
    bool hotOK = true;
    static constexpr COLORREF ink = RGB(237, 245, 255), blue = RGB(135, 211, 255),
                              muted = RGB(155, 178, 204), bg = RGB(15, 22, 34), tile = RGB(26, 38, 55);
    int px(int n) { return lroundf(n * scale); }
    void box(HDC d, int x, int y, int w, int height, COLORREF color, int rad = 12) {
        auto brush = CreateSolidBrush(color);
        auto prev = SelectObject(d, brush);
        auto pen = SelectObject(d, GetStockObject(NULL_PEN));
        RoundRect(d, px(x), px(y), px(x + w) + 1, px(y + height) + 1, px(rad), px(rad));
        SelectObject(d, pen);
        SelectObject(d, prev);
        DeleteObject(brush);
    }
    void text(HDC d, int x, int y, int w, const wstring &s, int size = 15, COLORREF color = ink,
              int weight = 400, UINT align = DT_LEFT) {
        auto font = CreateFont(-px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                               CLEARTYPE_QUALITY, 0, L"Segoe UI");
        auto prev = SelectObject(d, font);
        SetTextColor(d, color);
        SetBkMode(d, TRANSPARENT);
        RECT r{px(x), px(y), px(x + w), px(y + 32)};
        DrawText(d, s.c_str(), -1, &r, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(d, prev);
        DeleteObject(font);
    }
    void paint(HWND target) {
        PAINTSTRUCT ps;
        auto dc = BeginPaint(target, &ps);
        RECT rc;
        GetClientRect(target, &rc);
        auto d = CreateCompatibleDC(dc);
        auto img = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        auto old = SelectObject(d, img);
        box(d, 0, 0, 850, 680, bg, 0);
        if (target == hud)
            text(d, 14, 3, 470, stats, 14, blue);
        else {
            const wchar_t *pages[] = {L"Общие",          L"Снегопад",    L"Физика",
                                      L"Взаимодействие", L"Внешний вид", L"Производительность",
                                      L"Управление"};
            box(d, 0, 0, 225, 660, RGB(20, 30, 45), 0);
            text(d, 22, 24, 200, L"❄  SnowDesktop", 21, blue, 650);
            for (int j = 0; j < 7; j++) {
                int y = 87 + 48 * j;
                if (page == j) {
                    box(d, 12, y, 201, 41, RGB(36, 60, 82));
                    box(d, 12, y + 10, 4, 21, blue, 4);
                }
                text(d, 28, y + 4, 185, pages[j], 16, page == j ? ink : muted, page == j ? 600 : 400);
            }
            text(d, 251, 24, 465, pages[page], 24, ink, 600);
            text(d, 26, 564, 192, L"Сохраняется автоматически", 13, muted);
            int y = 81;
            for (int i = 0; i < N; i++)
                if (fields[i].page == page) {
                    auto &f = fields[i];
                    int v = cfg[i];
                    box(d, 250, y, 552, 54, tile);
                    text(d, 267, y + 11, 260, f.label);
                    if (!f.options.empty()) {
                        box(d, 536, y + 8, 249, 38, RGB(36, 55, 76));
                        text(d, 548, y + 11, 228, f.options[v] + L"   ▾", 15, blue, 500, DT_RIGHT);
                    } else if (f.hi == 1) {
                        box(d, 739, y + 16, 44, 23, v ? blue : muted, 23);
                        box(d, 742 + 21 * v, y + 19, 17, 17, bg, 17);
                    } else {
                        int pos = 514 + int(206.f * (v - f.lo) / (f.hi - f.lo));
                        box(d, 514, y + 25, 206, 5, RGB(57, 77, 101));
                        box(d, 514, y + 25, pos - 514, 5, blue);
                        box(d, pos - 8, y + 19, 16, 16, blue, 16);
                        text(d, 733, y + 11, 48, to_wstring(v), 15, blue, 600, DT_RIGHT);
                    }
                    y += 60;
                }
            if (page == 6 || page == 3) {
                text(d, 257, y + 23, 526, L"Удерживайте клавишу взаимодействия и кнопку сбора.", 15, blue);
                text(d, 257, y + 56, 526, L"Ведите по снегу, поднимите ком и отпустите для броска.", 15,
                     muted);
                text(d, 257, y + 88, 526,
                     L"Добавьте Ctrl для лопаты. Для очистки нажмите " +
                         wstring(cfg[Button] == 1 ? L"ЛКМ." : L"ПКМ."),
                     15, muted);
                if (!hotOK)
                    text(d, 257, y + 130, 520, L"Горячая клавиша занята. Выберите другую.", 15,
                         RGB(255, 179, 139));
            }
            if (page == 0) {
                text(d, 257, y + 28, 520, L"Управление из трея", 18, blue, 600);
                text(d, 257, y + 68, 530, L"Левый щелчок по снежинке открывает настройки.", 15, muted);
                text(d, 257, y + 98, 530, L"Правый щелчок открывает меню паузы, очистки и выхода.", 15,
                     muted);
            }
            if (page == 4)
                text(d, 257, y + 24, 540, L"Поставьте три кома друг на друга, начиная с самого большого.",
                     15, muted);
            text(d, 254, 564, 545, stats, 14, muted);
        }
        BitBlt(dc, 0, 0, rc.right, rc.bottom, d, 0, 0, SRCCOPY);
        SelectObject(d, old);
        DeleteObject(img);
        DeleteDC(d);
        EndPaint(target, &ps);
    }
    int click(int x, int y, bool move) {
        x = int(x / scale);
        y = int(y / scale);
        if (!move && x < 225 && y >= 87 && y < 423) {
            page = (y - 87) / 48;
            InvalidateRect(h, nullptr, FALSE);
            return -1;
        }
        int row = 81;
        for (int i = 0; i < N; i++)
            if (fields[i].page == page) {
                auto &f = fields[i];
                if ((move && i == drag) || (!move && y >= row && y < row + 54 && x >= 490)) {
                    if (!f.options.empty()) {
                        auto m = CreatePopupMenu();
                        for (int j = 0; j < int(f.options.size()); j++)
                            AppendMenu(m, j == cfg[i] ? MF_CHECKED : 0, j + 1, f.options[j].c_str());
                        POINT p{px(536), px(row + 48)};
                        ClientToScreen(h, &p);
                        int id = TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, h, nullptr);
                        DestroyMenu(m);
                        if (!id)
                            return -1;
                        cfg[i] = id - 1;
                    } else if (f.hi == 1)
                        cfg[i] = !cfg[i];
                    else {
                        drag = i;
                        SetCapture(h);
                        cfg[i] = clamp(int(roundf(f.lo + (x - 514) * (f.hi - f.lo) / 206.f)), f.lo, f.hi);
                    }
                    if (i == Weather)
                        preset(cfg);
                    if (i >= Rate && i <= Turb)
                        cfg[Weather] = 5;
                    return i;
                }
                row += 60;
            }
        return -1;
    }
    void resize() {
        scale = GetDpiForWindow(h) / 96.f;
        MONITORINFO mi{};
        mi.cbSize = sizeof mi;
        GetMonitorInfo(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
        scale = min(scale, min((mi.rcWork.bottom - mi.rcWork.top - 50) / 612.f,
                               (mi.rcWork.right - mi.rcWork.left - 20) / 830.f));
        RECT rc{0, 0, px(828), px(612)};
        AdjustWindowRectExForDpi(&rc, GetWindowLong(h, GWL_STYLE), FALSE, WS_EX_TOOLWINDOW,
                                 GetDpiForWindow(h));
        SetWindowPos(h, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
                     SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
    }
};
