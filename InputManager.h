#pragma once
#include "SnowSimulation.h"
#include <deque>
struct InputManager {
    SnowSimulation &sim;
    Settings &cfg;
    struct Sample {
        float x, y;
        ULONGLONG t;
    };
    deque<Sample> history;
    bool enabled = true, shovel = false;
    UINT captured = 0;
    inline static InputManager *self{};
    HHOOK hook{};
    InputManager(SnowSimulation &s) : sim(s), cfg(s.cfg) {
        self = this;
        hook = SetWindowsHookEx(WH_MOUSE_LL, mouse, GetModuleHandle(nullptr), 0);
        if (!hook)
            fprintf(stderr, "Mouse error %lu\n", GetLastError());
    }
    ~InputManager() {
        if (hook)
            UnhookWindowsHookEx(hook);
        self = nullptr;
    }
    static bool pressed(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
    bool modifier() {
        return cfg[Mod] == 0   ? pressed(VK_SHIFT)
               : cfg[Mod] == 1 ? pressed(VK_MENU)
                               : pressed(VK_SHIFT) && pressed(VK_MENU);
    }
    bool visible(POINT p) {
        HWND h = WindowFromPoint(p);
        if (cfg[Mode])
            return GetAncestor(h, GA_ROOT) != FindWindow(L"SnowPanel", nullptr);
        return h == WindowTracker::list || GetAncestor(h, GA_ROOT) == shellHost();
    }
    void record(float x, float y) {
        auto now = GetTickCount64();
        while (history.size() > 1 && now - history[1].t >= 115)
            history.pop_front();
        if (history.empty() || now > history.back().t)
            history.push_back({x, y, now});
    }
    bool click(UINT msg, POINT p) {
        if (captured && msg == captured + 1) {
            if (sim.held >= 0) {
                sim.drag(p.x, p.y);
                record(p.x, p.y);
                auto q = history.front();
                float dt = max(.016f, (GetTickCount64() - q.t) * .001f);
                sim.release((p.x - q.x) / dt, (p.y - q.y) / dt);
            }
            captured = 0;
            shovel = false;
            return true;
        }
        if (!enabled || !cfg[Interact] || captured || !modifier() || !PtInRect(&sim.area, p))
            return false;
        UINT main[] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
        if (!visible(p))
            return false;
        if (msg == main[cfg[Button]]) {
            if (pressed(VK_CONTROL)) {
                auto b = sim.at(p.x, p.y, 22);
                if (!b || !b->active)
                    return false;
                shovel = true;
                sim.dig(p.x, p.y, 37, 1, true);
            } else if (!sim.grab(p.x, p.y))
                return false;
            history.clear();
            record(p.x, p.y);
            captured = msg;
            return true;
        }
        if (msg == UINT(cfg[Button] == 1 ? WM_LBUTTONDOWN : WM_RBUTTONDOWN)) {
            if (auto b = sim.at(p.x, p.y, 3); b && (b->active || !b->stains.empty())) {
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
        POINT p{};
        GetCursorPos(&p);
        bool moved = p.x != sim.mx || p.y != sim.my;
        if (captured)
            record(p.x, p.y);
        bool active =
            captured || (moved && cfg[Interact] && !modifier() && PtInRect(&sim.area, p) && visible(p));
        if (active)
            sim.motion(p.x, p.y, dt, shovel);
        else {
            sim.mx = p.x;
            sim.my = p.y;
        }
        return active;
    }
};
