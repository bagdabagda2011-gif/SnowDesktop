#pragma once
#include "windows/DesktopIconTracker.h"
#include "app/Settings.h"
#include <future>
struct Display {
    RECT bounds, work;
    wstring name;
};
inline vector<Display> displays() {
    vector<Display> out;
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL {
            MONITORINFOEX mi{};
            mi.cbSize = sizeof(mi);
            GetMonitorInfo(m, &mi);
            ((vector<Display> *)p)->push_back({mi.rcMonitor, mi.rcWork, mi.szDevice});
            return TRUE;
        },
        (LPARAM)&out);
    return out;
}
inline bool ordinary(HWND h, RECT &r) {
    DWORD pid{};
    GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId() || !IsWindowVisible(h) || IsIconic(h) ||
        GetWindowLongPtr(h, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE))
        return false;
    wchar_t name[128]{};
    GetClassName(h, name, 128);
    if (!wcscmp(name, L"Progman") || !wcscmp(name, L"WorkerW") || !wcsncmp(name, L"Shell_", 6) ||
        !wcscmp(name, L"Windows.UI.Core.CoreWindow"))
        return false;
    DWORD cloak = 0;
    DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloak, sizeof cloak);
    if (cloak || FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r)))
        return false;
    return r.right - r.left > 50 && r.bottom - r.top > 30 && MonitorFromRect(&r, MONITOR_DEFAULTTONULL);
}
inline bool fullscreen() {
    HWND h = GetForegroundWindow();
    RECT r{};
    if (!h || !ordinary(h, r))
        return false;
    MONITORINFO m{};
    m.cbSize = sizeof m;
    GetMonitorInfo(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &m);
    auto a = m.rcMonitor;
    return r.left <= a.left && r.top <= a.top && r.bottom >= a.bottom && r.right >= a.right;
}
struct WindowTracker {
    future<vector<Box>> pending;
    bool loaded = false;
    // The initial snapshot is synchronous. Subsequent Shell calls never block the render loop.
    bool snapshotReady() {
        return pending.valid() && pending.wait_for(chrono::seconds(0)) == future_status::ready;
    }
    vector<Display> screens;
    vector<Box> icons;
    inline static bool dirty = true, iconsDirty = true;
    inline static HWND list{};
    HWINEVENTHOOK events{}, moves{};
    static void CALLBACK change(HWINEVENTHOOK, DWORD ev, HWND h, LONG obj, LONG, DWORD, DWORD) {
        if (!h)
            return;
        if (h == list)
            iconsDirty = true;
        if (obj == OBJID_WINDOW && (!GetParent(h) || ev == EVENT_OBJECT_DESTROY))
            dirty = true;
    }
    WindowTracker() {
        events = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, change, 0, 0,
                                 WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        moves = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, change, 0, 0,
                                WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    }
    ~WindowTracker() {
        if (events)
            UnhookWinEvent(events);
        if (moves)
            UnhookWinEvent(moves);
    }
    RECT reset(Settings &s) {
        screens = displays();
        if (s[Monitor] > int(screens.size()))
            s[Monitor] = 0;
        if (s[Monitor])
            screens = {screens[s[Monitor] - 1]};
        RECT a{};
        for (auto &d : screens)
            UnionRect(&a, &a, &d.bounds);
        dirty = iconsDirty = true;
        return a;
    }
    vector<Box> scan(bool top) {
        vector<Box> boxes;
        if (top)
            EnumWindows(
                [](HWND h, LPARAM p) -> BOOL {
                    RECT r{};
                    if (ordinary(h, r) && !(GetWindowLongPtr(h, GWL_EXSTYLE) & WS_EX_TRANSPARENT)) {
                        MONITORINFO mi{};
                        mi.cbSize = sizeof mi;
                        HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
                        bool canRoof = !IsZoomed(h);
                        if (canRoof && mon && GetMonitorInfo(mon, &mi))
                            canRoof = r.top > mi.rcWork.top + 2;
                        ((vector<Box> *)p)
                            ->push_back({L"W" + to_wstring((uintptr_t)h), float(r.left), float(r.top),
                                         float(r.right - r.left), float(r.bottom - r.top), 2, canRoof});
                    }
                    return TRUE;
                },
                (LPARAM)&boxes);
        if (snapshotReady()) {
            try {
                icons = pending.get();
            } catch (...) {
                fprintf(stderr, "Shell refresh failed\n");
            }
        }
        if (iconsDirty && !pending.valid()) {
            list = iconsView();
            iconsDirty = false;
            if (!loaded) {
                try {
                    icons = readIcons();
                    loaded = true;
                } catch (HRESULT hr) {
                    fprintf(stderr, "Shell %lx\n", hr);
                }
            } else
                pending = async(launch::async, [] {
                    check(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
                    struct Apartment {
                        ~Apartment() { CoUninitialize(); }
                    } apartment;
                    return readIcons();
                });
        }
        for (auto &b : icons)
            for (auto &d : screens)
                if (PtInRect(&d.bounds, {LONG(b.x + b.w / 2), LONG(b.y + b.h / 2)})) {
                    boxes.push_back(b);
                    break;
                }
        for (auto &d : screens) {
            auto &a = d.bounds;
            boxes.push_back({d.name, float(a.left), float(d.work.bottom), float(a.right - a.left), 1, 0});
        }
        dirty = false;
        return boxes;
    }
};
