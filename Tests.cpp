#include "SnowSimulation.h"
#include "Preferences.h"
#include <cstdlib>
void verify(bool ok, const char *name) {
    if (!ok) {
        printf("FAIL %s\n", name);
        exit(1);
    }
    printf("OK %s\n", name);
}
float total(SnowAccumulation &s) {
    float m = 0;
    for (auto &b : s.shelves) {
        for (float h : b.heights)
            m += h * b.pitch * s.density();
        for (auto &p : b.stains)
            m += p.m;
    }
    for (auto &p : s.dust)
        m += p.mass;
    return m;
}
#include "WindowTracker.h"
int shellTest() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitialize(nullptr);
    Settings cfg;
    WindowTracker tracker;
    RECT area = tracker.reset(cfg);
    auto geo = tracker.scan(false);
    SnowSimulation sim(cfg, area);
    sim.rng.seed(120);
    sim.sync(geo);
    verify(!tracker.icons.empty(), "real Shell icons");
    auto goal = *max_element(tracker.icons.begin(), tracker.icons.end(),
                             [](auto &a, auto &b) { return a.y < b.y; });
    auto floorY = geo.back().y;
    float x = goal.x + goal.w / 2;
    cfg[Gain] = 350;
    cfg[Count] = 1450;
    sim.advance(32);
    cfg[Rate] = 0;
    float from = x + (x < area.left + 140 ? 95 : -95);
    verify(sim.grab(from, floorY - 2), "grab accumulated snow");
    sim.drag(x, floorY - 2);
    sim.drag(x, goal.y + goal.h + 35);
    sim.release(0, -940);
    sim.advance(.18);
    bool hit = false;
    for (auto &s : sim.shelves)
        if (s.id == goal.id && !s.stains.empty())
            hit = true;
    verify(hit, "roll lift throw and attach by real Shell identity");
    CoUninitialize();
    return 0;
}
void testRunEntry() {
    // Never touch the real Run key in tests.
    wstring path = L"Software\\SnowDesktopTest-" + to_wstring(GetCurrentProcessId()) + L"-" +
                   to_wstring(GetTickCount64());
    HKEY key{};
    DWORD created{};
    verify(RegCreateKeyEx(HKEY_CURRENT_USER, path.c_str(), 0, nullptr, REG_OPTION_VOLATILE,
                          KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, &created) == ERROR_SUCCESS &&
               created == REG_CREATED_NEW_KEY,
           "isolated temporary settings");
    const wstring ours = LR"("C:\Example Folder\SnowDesktop.exe")";
    const wstring other = LR"("D:\Another Folder\SnowDesktop.exe")";
    bool own = updateRunEntry(key, ours, true) && readRunEntry(key, ours) == RunEntry::ours;
    bool protectedEntry = !updateRunEntry(key, other, true) && !updateRunEntry(key, other, false) &&
                          readRunEntry(key, ours) == RunEntry::ours;
    bool off = updateRunEntry(key, ours, false) && readRunEntry(key, ours) == RunEntry::missing;
    RegCloseKey(key);
    verify(RegDeleteKey(HKEY_CURRENT_USER, path.c_str()) == ERROR_SUCCESS, "temporary settings removed");
    verify(own && off, "enable and disable own entry");
    verify(protectedEntry, "preserve unrelated startup command");
}
int main(int argc, char **argv) {
    if (argc == 2 && string(argv[1]) == "--shell")
        return shellTest();
    testRunEntry();
    Settings cfg;
    cfg[Melt] = 0;
    Box floorBox{L"floor", 0, 600, 800, 1, 0}, icon{L"icon", 120, 200, 48, 48, 1};
    SnowAccumulation s(cfg, {0, 0, 800, 620});
    s.sync({icon, floorBox});
    s.deposit(s.shelves[0], 144, 60);
    for (int i = 0; i < 80; i++)
        s.settle(.025f);
    verify(abs(total(s) - 60) < .01 && s.shelves[0].heights[5] > 0, "slope and mass");
    s.sync({floorBox});
    verify(!s.dust.empty(), "release");
    for (int i = 0; i < 240; i++)
        s.snowfall(1.f / 120);
    verify(abs(total(s) - 60) < .01 && s.dust.empty(), "collapse and redeposit");
    cfg[Rate] = 0;
    SnowSimulation a(cfg, {0, 0, 800, 620});
    a.sync({floorBox});
    for (int i = 0; i < 200; i++)
        a.deposit(a.shelves[0], 4.f * i, 80);
    verify(a.grab(100, 593), "grab");
    a.drag(240, 590);
    verify(a.shelves[0].heights[40] < 1 && abs(total(a) + a.balls[0].m - 16000) < .1, "track and mass");
    a.drag(240, 350);
    a.release(410, -350);
    a.advance(.2);
    verify(a.balls[0].y < 350, "launch");
    for (int fps : {20, 30, 60, 144}) {
        SnowSimulation b(cfg, {0, 0, 800, 620});
        b.sync({floorBox});
        b.balls.push_back({240, 350, 200, 410, -350});
        for (int i = 0; i < fps; i++)
            b.advance(1. / fps);
        verify(b.ticks == 120 && abs(b.balls[0].x - 620.5) < 2, "fixed dt");
    }
    SnowSimulation c(cfg, {0, 0, 800, 620});
    c.sync({icon, floorBox});
    c.balls.push_back({144, 263, 90, 0, -4500});
    c.advance(.025);
    verify(c.balls.empty() && !c.shelves[0].stains.empty() && abs(total(c) - 90) < .02,
           "high speed icon and fragments");
    icon.x += 140;
    c.sync({icon, floorBox});
    verify(!c.shelves[0].stains.empty() && abs(total(c) - 90) < .02, "moving icon");
    c.clean(c.shelves[0]);
    verify(c.shelves[0].stains.empty() && abs(total(c) - 90) < .02, "clean");
    SnowSimulation man(cfg, {0, 0, 800, 620});
    man.sync({floorBox});
    man.balls = {{400, 570, 3251}, {400, 518, 1749}, {400, 481, 813}};
    man.advance(.5);
    verify(man.balls[2].level == 3, "stack three balls");
    man.sync({});
    man.advance(.1);
    verify(man.balls[2].level == 0, "lose support");
    verify(sweepDisk(0, 195, 600, 195, 5, icon, 200) && !sweepDisk(0, 194, 600, 194, 5, icon, 200),
           "swept tangent and near miss");
    Box win{L"win", 200, 150, 260, 220, 2};
    c.sync({win, icon, floorBox});
    verify(!c.shelves[1].visible[5] && c.landing(icon.x + 24, 199, 203) == nullptr, "window hides icon");
    c.deposit(c.shelves[0], 300, 27);
    float old = total(c);
    win.w = 160;
    win.x += 50;
    c.sync({win, icon, floorBox});
    verify(abs(total(c) - old) < .03 && !c.dust.empty(), "window resize and shake");
    c.sync({icon, floorBox});
    verify(abs(total(c) - old) < .03, "window removal");
    SnowSimulation empty(cfg, {0, 0, 800, 620});
    empty.sync({floorBox});
    empty.balls.push_back({200, 300, 160});
    empty.grab(200, 300);
    empty.drag(605, 305);
    verify(empty.balls[0].m == 160, "no growth on empty ground");
    empty.release(0, 0);
    empty.balls.push_back({520, 305, 160, 3500, 0});
    empty.advance(.025);
    verify(empty.balls[0].vx > 0, "ball collision transfers momentum");
}
