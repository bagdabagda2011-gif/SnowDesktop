#pragma once
#include "windows/WindowTracker.h"
#include "physics/Simulation.h"
#include <deque>
struct InputManager {
    Simulation &sim;
    Settings &cfg;
    using Clock = chrono::steady_clock;
    struct Sample {
        float x, y;
        Clock::time_point t;
    };
    deque<Sample> history;
    HWND panelHwnd{}, cachedShell{};
    bool enabled = true, shovel = false;
    UINT captured = 0;
    inline static InputManager *self{};
    HHOOK hook{};
    InputManager(Simulation &s, HWND panel = nullptr) : sim(s), cfg(s.cfg), panelHwnd(panel) {
        self = this;
        cachedShell = shellHost();
        hook = SetWindowsHookEx(WH_MOUSE_LL, mouse, GetModuleHandle(nullptr), 0);
        if (!hook)
            fprintf(stderr, "Mouse error %lu\n", GetLastError());
    }
    ~InputManager() {
        if (hook)
            UnhookWindowsHookEx(hook);
        self = nullptr;
    }
    void refreshWindows() { cachedShell = shellHost(); }
    void cancel() {
        captured = 0;
        shovel = false;
        history.clear();
        if (sim.winter.held >= 0)
            sim.winter.release(0, 0);
    }
    static bool pressed(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
    bool modifier() {
        return cfg[Mod] == 0   ? pressed(VK_SHIFT)
               : cfg[Mod] == 1 ? pressed(VK_MENU)
                               : pressed(VK_SHIFT) && pressed(VK_MENU);
    }
    bool visible(POINT p) {
        HWND h = WindowFromPoint(p);
        if (!h)
            return false;
        HWND root = GetAncestor(h, GA_ROOT);
        if (cfg[Mode])
            return !panelHwnd || root != panelHwnd;
        return h == WindowTracker::list || (cachedShell && root == cachedShell);
    }
    void record(float x, float y) {
        auto now = Clock::now();
        constexpr auto window = chrono::milliseconds(115);
        while (history.size() > 1 && now - history[1].t >= window)
            history.pop_front();
        if (history.empty() || now > history.back().t)
            history.push_back({x, y, now});
    }
    bool click(UINT msg, POINT p) {
        if (captured && msg == captured + 1) {
            if (sim.winter.held >= 0) {
                sim.winter.drag(p.x, p.y);
                record(p.x, p.y);
                auto q = history.front();
                float dt = max(.012f, chrono::duration<float>(Clock::now() - q.t).count());
                sim.winter.release((p.x - q.x) / dt, (p.y - q.y) / dt);
            }
            captured = 0;
            shovel = false;
            return true;
        }
        if (cfg[Season] == Fireflies || !enabled || !cfg[Interact] || captured || !modifier() ||
            !PtInRect(&sim.area, p))
            return false;
        UINT main[] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
        if (!visible(p))
            return false;
        if (msg == main[cfg[Button]]) {
            if (pressed(VK_CONTROL) || (cfg[Season] != Winter && cfg[Season] != Fireflies)) {
                if (!sim.canSweep(p.x, p.y) || sim.dig(p.x, p.y, 37, 1, true) <= 0)
                    return false;
                shovel = true;
            } else if (!sim.winter.grab(p.x, p.y))
                return false;
            history.clear();
            record(p.x, p.y);
            captured = msg;
            return true;
        }
        if (msg == UINT(cfg[Button] == 1 ? WM_LBUTTONDOWN : WM_RBUTTONDOWN)) {
            if (auto b = sim.at(p.x, p.y, 5, true)) {
                sim.clean(*b);
                captured = msg;
                return true;
            }
        }
        return false;
    }
    static LRESULT CALLBACK mouse(int code, WPARAM msg, LPARAM param) {
        if (code == HC_ACTION && self && msg >= WM_LBUTTONDOWN && msg <= WM_MBUTTONUP &&
            self->click(UINT(msg), ((MSLLHOOKSTRUCT *)param)->pt))
            return 1;
        return CallNextHookEx(nullptr, code, msg, param);
    }
    bool poll(float dt) {
        if (captured && !enabled)
            cancel();
        POINT p{};
        GetCursorPos(&p);
        bool moved = p.x != sim.mx || p.y != sim.my;
        if (captured)
            record(p.x, p.y);
        bool modHeld = cfg[Season] != Fireflies && modifier();
        bool overDesktop = cfg[Interact] && PtInRect(&sim.area, p) && visible(p);
        if (modHeld && overDesktop && sim.winter.held < 0 && enabled) {
            bool sweep = pressed(VK_CONTROL) || cfg[Season] != Winter;
            bool primary = sweep ? sim.canSweep(p.x, p.y) : sim.winter.canGrab(p.x, p.y);
            sim.hint = primary ? 1 : sim.at(p.x, p.y, 5, true) ? 2 : 0;
        } else {
            sim.hint = 0;
        }
        bool active = captured || (moved && !modHeld && overDesktop);
        if (active)
            sim.motion(p.x, p.y, dt, shovel);
        else {
            sim.mx = p.x;
            sim.my = p.y;
        }
        return active || sim.hint != 0;
    }
};
