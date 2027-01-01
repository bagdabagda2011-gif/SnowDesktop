#include "windows/WindowTracker.h"
#include "windows/InputManager.h"
#include "app/PerformanceMonitor.h"
#include "ui/Panel.h"
#include <memory>
struct Application {
    HANDLE timer =
        CreateWaitableTimerEx(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    ~Application() {
        if (timer)
            CloseHandle(timer);
    }
    Settings cfg;
    SeasonStore preferences;
    WindowTracker tracker;
    Panel panel{nullptr, nullptr, cfg};
    TrayManager tray;
    PerformanceMonitor perf;
    unique_ptr<Renderer> renderer;
    unique_ptr<Simulation> sim;
    unique_ptr<InputManager> input;
    bool paused = false, reset = true, save = false, game = false, battery = false, quit = false;
    UINT taskbar = RegisterWindowMessage(L"TaskbarCreated");
    inline static Application *app{};
    void monitors() {
        auto &f = fields[Monitor];
        f.options.resize(1);
        for (auto &d : displays())
            f.options.push_back(L"Экран " + to_wstring(f.options.size()) + L"   " +
                                to_wstring(d.bounds.right - d.bounds.left) + L" × " +
                                to_wstring(d.bounds.bottom - d.bounds.top));
        f.hi = int(f.options.size()) - 1;
        cfg[Monitor] = clamp(cfg[Monitor], 0, f.hi);
    }
    void hotkey() {
        UnregisterHotKey(panel.h, 1);
        int key[] = {'S', 'N', VK_F8};
        panel.hotOK = cfg[Hot] == 3 ||
                      RegisterHotKey(panel.h, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, key[cfg[Hot]]);
    }
    bool scanWindows() const { return cfg[Mode] || cfg[WindowRoofs]; }
    void change(int key) {
        if (key < 0)
            return;
        if (key == Startup)
            startup(cfg, true);
        if (key == Hot)
            hotkey();
        if (key == Monitor)
            reset = true;
        if (key == Mode && renderer) {
            renderer->order(cfg[Mode]);
            tracker.dirty = true;
        }
        if (key == WindowRoofs || key == Mode) {
            if (input)
                input->cancel();
            if (sim)
                sim->sync(tracker.scan(scanWindows()));
        }
        if (key == Interact && !cfg[Interact] && input)
            input->cancel();
        if (key == Season) {
            if (preferences.selected == cfg[Season])
                return;
            preferences.select(cfg, cfg[Season]);
            if (input)
                input->cancel();
            if (sim)
                sim->setSeason(cfg[Season]);
            tracker.dirty = true;
        }
        save = true;
        InvalidateRect(panel.h, nullptr, FALSE);
    }
    void command(int id) {
        if (id == 1) {
            ShowWindow(panel.h, SW_SHOWNORMAL);
            SetForegroundWindow(panel.h);
        }
        if (id == 2)
            paused = !paused;
        if (id == 3 && sim) {
            if (input)
                input->cancel();
            sim->setSeason(cfg[Season]);
            sim->shelves.clear();
            sim->sync(tracker.scan(scanWindows()));
            sim->airborne.clear();
            if (renderer) {
                renderer->season = float(cfg[Season]);
                renderer->present();
            }
        }
        if (id == 4) {
            cfg[Mode] ^= 1;
            change(Mode);
        }
        if (id == 5) {
            cfg[Interact] ^= 1;
            change(Interact);
        }
        if (id == 6)
            quit = true;
        if (id >= 10 && id < 10 + SeasonCount) {
            cfg[Season] = id - 10;
            change(Season);
        }
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        auto &a = *app;
        auto &p = a.panel;
        if (a.taskbar && m == a.taskbar && h == p.h) {
            a.tray.install();
            a.reset = true;
            return 0;
        }
        switch (m) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            p.paint(h);
            return 0;
        case WM_CLOSE:
            ShowWindow(h, SW_HIDE);
            return 0;
        case WM_QUERYENDSESSION:
            return TRUE;
        case WM_ENDSESSION:
            if (w)
                a.quit = true;
            return 0;
        case WM_HOTKEY:
            if (h == p.h && w == 1 && p.hotOK && a.cfg[Hot] != 3)
                a.command(5);
            return 0;
        case WM_DISPLAYCHANGE:
            a.monitors();
            a.reset = true;
            return 0;
        case WM_SETTINGCHANGE:
            if (w == SPI_SETWORKAREA)
                a.reset = true;
            break;
        case WM_DPICHANGED:
            if (h == p.h && l) {
                RECT r = *(RECT *)l;
                SetWindowPos(h, nullptr, r.left, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                p.resize();
            }
            return 0;
        case WM_LBUTTONDOWN:
            a.change(p.click(GET_X_LPARAM(l), GET_Y_LPARAM(l), false));
            return 0;
        case WM_MOUSEMOVE:
            if (p.drag >= 0)
                a.change(p.click(GET_X_LPARAM(l), GET_Y_LPARAM(l), true));
            return 0;
        case WM_LBUTTONUP:
        case WM_CAPTURECHANGED:
            p.drag = -1;
            if (GetCapture() == h)
                ReleaseCapture();
            return 0;
        case WM_KEYDOWN:
            if (w == VK_ESCAPE)
                ShowWindow(h, SW_HIDE);
            return 0;
        case trayMessage:
            if (h != p.h || w != a.tray.n.uID)
                return 0;
            if (l == WM_LBUTTONUP)
                a.command(1);
            if (l == WM_RBUTTONUP)
                a.command(a.tray.menu(a.paused, a.cfg));
            return 0;
        }
        return DefWindowProc(h, m, w, l);
    }
    void create(HINSTANCE inst) {
        app = this;
        monitors();
        preferences.config(cfg, false);
        startup(cfg, false);
        WNDCLASS wc{};
        wc.hInstance = inst;
        wc.lpfnWndProc = DefWindowProc;
        wc.lpszClassName = L"SnowLayer";
        RegisterClass(&wc);
        wc.lpfnWndProc = proc;
        wc.lpszClassName = L"SnowPanel";
        wc.hIcon = LoadIcon(inst, MAKEINTRESOURCE(101));
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        panel.h =
            CreateWindowEx(WS_EX_TOOLWINDOW, wc.lpszClassName, L"SnowDesktop", WS_CAPTION | WS_SYSMENU, 80,
                           60, 820, 610, nullptr, nullptr, inst, nullptr);
        if (!panel.h)
            throw E_FAIL;
        BOOL dark = TRUE;
        DwmSetWindowAttribute(panel.h, 20, &dark, sizeof dark);
        panel.resize();
        panel.hud = CreateWindowEx(
            WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
            wc.lpszClassName, L"", WS_POPUP, 12, 12, 490, 38, nullptr, nullptr, inst, nullptr);
        SetLayeredWindowAttributes(panel.hud, 0, 222, LWA_ALPHA);
        hotkey();
        tray.init(panel.h);
    }
    void rebuild() {
        input.reset();
        renderer.reset();
        auto bounds = tracker.reset(cfg);
        renderer = make_unique<Renderer>();
        renderer->setup(bounds, cfg[Mode]);
        sim = make_unique<Simulation>(cfg, bounds);
        sim->sync(tracker.scan(scanWindows()));
        input = make_unique<InputManager>(*sim, panel.h);
        reset = false;
    }
    void run(wstring args) {
        using namespace chrono;
        using Clock = steady_clock;
        ULONGLONG checkAt = 0, scanAt = 0, iconsAt = 0, busy = 0;
        bool profile = args == L"--profile" || args == L"--profile-full";
        bool wasSuspended = false;
        auto begin = Clock::now();
        auto before = Clock::now(), deadline = before;
        int failures = 0;
        if (args == L"--settings")
            command(1);
        while (!quit) {
            MSG msg;
            while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            if (quit)
                break;
            try {
                if (reset) {
                    rebuild();
                    begin = Clock::now();
                    checkAt = 0;
                    perf.last = GetTickCount64();
                    perf.frames = 0;
                }
                auto now = GetTickCount64();
                double elapsed = duration<double>(Clock::now() - begin).count();
                if (profile && elapsed >= 36)
                    break;
                if (now >= checkAt) {
                    checkAt = now + 650;
                    input->refreshWindows();
                    game = !profile && cfg[PauseGame] && fullscreen();
                    SYSTEM_POWER_STATUS status{};
                    battery = args != L"--profile-full" && GetSystemPowerStatus(&status) &&
                              status.ACLineStatus == 0;
                    if (save && panel.drag < 0) {
                        preferences.config(cfg, true);
                        save = false;
                    }
                    if (game)
                        ShowWindow(renderer->hwnd, SW_HIDE);
                    else
                        renderer->order(cfg[Mode]);
                    if (cfg[Stats] && !game) {
                        SetWindowPos(panel.hud, HWND_TOPMOST, renderer->x + 12, renderer->y + 12,
                                     panel.px(490), panel.px(38), SWP_SHOWWINDOW | SWP_NOACTIVATE);
                    } else
                        ShowWindow(panel.hud, SW_HIDE);
                }
                input->enabled = !paused && !game;
                if (now >= iconsAt) {
                    iconsAt = now + 3500;
                    tracker.iconsDirty = tracker.dirty = true;
                }
                if (!game && now >= scanAt &&
                    (tracker.snapshotReady() || tracker.iconsDirty || (scanWindows() && tracker.dirty))) {
                    scanAt = now + 65;
                    sim->sync(tracker.scan(scanWindows()));
                }
                auto start = Clock::now();
                if (!game && !paused) {
                    double dt = wasSuspended ? 1. / cfg.targetFps(now < busy, battery)
                                             : clamp(duration<double>(start - before).count(), .0001, .15);
                    wasSuspended = false;
                    before = start;
                    if (profile) {
                        if (elapsed >= 18) {
                            busy = now + 900;
                            sim->motion(sim->area.left + 600 + 400 * sin(elapsed * 4),
                                        sim->area.bottom - 40 + 30 * cos(elapsed * 3), float(dt));
                        }
                    } else if (input->poll(float(dt)))
                        busy = now + 900;
                    sim->advance(dt);
                    sim->draw(*renderer);
                    renderer->present();
                    failures = 0;
                    if (perf.tick(*sim)) {
                        if (profile) {
                            fprintf(stderr, "%5.2f %.1f FPS %.1f ms\n", elapsed, perf.fps,
                                    1000. / perf.fps);
                            fflush(stderr);
                        }
                        panel.stats = perf.value;
                        InvalidateRect(panel.h, nullptr, FALSE);
                        InvalidateRect(panel.hud, nullptr, FALSE);
                    }
                } else {
                    if (!wasSuspended)
                        input->cancel();
                    wasSuspended = true;
                    before = start;
                    panel.stats = L"Пауза";
                    perf.frames = 0;
                    perf.last = now;
                    InvalidateRect(panel.h, nullptr, FALSE);
                    InvalidateRect(panel.hud, nullptr, FALSE);
                }
                int fps = cfg.targetFps(now < busy, battery);
                // Preserve phase across timer jitter without accumulating catch-up frames.
                auto budget = microseconds(paused || game ? 180000 : 1000000 / fps);
                if (deadline < start - budget / 2 || deadline > start + budget)
                    deadline = start;
                deadline += budget;
                do {
                    auto ms = duration<double, milli>(deadline - Clock::now()).count();
                    if (ms <= 0 || quit)
                        break;
                    LARGE_INTEGER due{};
                    due.QuadPart = -max(1LL, LONGLONG(ms * 10000));
                    bool armed = timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
                    DWORD wait =
                        MsgWaitForMultipleObjectsEx(armed ? 1 : 0, armed ? &timer : nullptr,
                                                    DWORD(ceil(ms)), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                    if (wait == WAIT_TIMEOUT || (armed && wait == WAIT_OBJECT_0))
                        break;
                    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                        TranslateMessage(&msg);
                        DispatchMessage(&msg);
                    }
                } while (!reset);
            } catch (HRESULT hr) {
                fprintf(stderr, "DirectX %lx\n", hr);
                if (++failures > 3)
                    throw;
                reset = true;
                Sleep(200);
            }
        }
        if (save)
            preferences.config(cfg, true);
        UnregisterHotKey(panel.h, 1);
        input.reset();
        renderer.reset();
        DestroyWindow(panel.hud);
        DestroyWindow(panel.h);
    }
};
// Render one off-screen frame without reading preferences or registering input hooks.
static int checkGraphics(HINSTANCE inst) {
    WNDCLASS wc{};
    wc.hInstance = inst;
    wc.lpfnWndProc = DefWindowProc;
    wc.lpszClassName = L"SnowLayer";
    if (!RegisterClass(&wc))
        return 1;
    try {
        Settings cfg;
        RECT bounds{0, 0, 640, 360};
        Renderer renderer;
        renderer.setup(bounds, false, false);
        Simulation simulation(cfg, bounds);
        simulation.sync({{L"test", 0, 340, 640, 1, 0}});
        for (int season = 0; season < SeasonCount; season++) {
            cfg[Season] = season;
            simulation.setSeason(season);
            simulation.advance(1.0 / 30);
            simulation.draw(renderer);
            renderer.present(false);
        }
        return renderer.device->GetDeviceRemovedReason() == S_OK ? 0 : 1;
    } catch (...) {
        return 1;
    }
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR args, int) {
    if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32))
        return 1;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (wcscmp(args, L"--check-graphics") == 0) {
        if (FAILED(CoInitialize(nullptr)))
            return 1;
        int result = checkGraphics(inst);
        CoUninitialize();
        return result;
    }
    HANDLE mutex = CreateMutex(nullptr, FALSE, L"Local\\SnowDesktop_1");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND h = FindWindow(L"SnowPanel", L"SnowDesktop");
        if (h) {
            ShowWindowAsync(h, SW_SHOW);
            SetForegroundWindow(h);
        }
        return 0;
    }
    if (FAILED(CoInitialize(nullptr)))
        return 1;
    int result = 0;
    try {
        FILE *log{};
        auto path = folder() / L"events.log";
        _wfreopen_s(&log, path.c_str(), L"w", stderr);
        Application a;
        a.create(inst);
        a.run(args);
    } catch (...) {
        result = 1;
        MessageBox(nullptr, L"Ошибка запуска. Журнал находится в %LOCALAPPDATA%\\SnowDesktop.",
                   L"SnowDesktop", MB_ICONERROR);
    }
    CoUninitialize();
    if (mutex)
        CloseHandle(mutex);
    return result;
}
