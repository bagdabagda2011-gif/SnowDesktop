#include "physics/Simulation.h"
#include "ui/SeasonPanel.h"
#include <cstdlib>
void verify(bool ok, const char *name) {
    if (!ok) {
        printf("FAIL %s\n", name);
        exit(1);
    }
    printf("OK %s\n", name);
}
float total(SurfaceSystem &s) {
    float m = 0;
    for (auto &b : s.shelves) {
        for (auto &rim : b.rims)
            m += rim.mass;
        for (float h : b.heights)
            m += h * b.pitch * s.density();
        for (auto &p : b.stains)
            m += p.m;
    }
    for (auto &p : s.dust)
        if (p.type != 4 || p.aux > .5f)
            m += p.mass;
    return m;
}
#include "windows/WindowTracker.h"
int shellTest() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitialize(nullptr);
    Settings cfg;
    WindowTracker tracker;
    RECT area = tracker.reset(cfg);
    auto geo = tracker.scan(false);
    Simulation sim(cfg, area);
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
    verify(sim.winter.grab(from, floorY - 2), "grab accumulated snow");
    sim.winter.drag(x, floorY - 2);
    sim.winter.drag(x, goal.y + goal.h + 35);
    sim.winter.release(0, -940);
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
int windowsTest() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitialize(nullptr);
    Settings cfg;
    WindowTracker tracker;
    RECT area = tracker.reset(cfg);
    auto geo = tracker.scan(true);
    int roofs = 0, occluders = 0;
    for (auto &b : geo)
        if (b.kind == 2) {
            if (b.roof)
                ++roofs;
            else
                ++occluders;
            printf("WIN %ls x=%.0f y=%.0f w=%.0f h=%.0f roof=%d\n", b.id.c_str(), b.x, b.y, b.w, b.h,
                   int(b.roof));
        }
    printf("Area %ld,%ld-%ld,%ld roofs=%d occluders=%d\n", area.left, area.top, area.right, area.bottom,
           roofs, occluders);
    verify(!geo.empty(), "scan(true) succeeded");
    CoUninitialize();
    return 0;
}

void testSeasons() {
    Settings s;
    verify(s.targetFps(false, false) == 60 && s.targetFps(true, false) == 60 &&
               s.targetFps(false, true) == 60 && s.targetFps(true, true) == 60,
           "fixed 60 on AC and battery");
    SeasonStore store;
    wchar_t path[MAX_PATH]{};
    wchar_t file[MAX_PATH]{};
    verify(GetTempPath(MAX_PATH, path) > 0 && GetTempFileName(path, L"sdq", 0, file) != 0,
           "unique test INI");
    WritePrivateProfileString(L"Snow", L"p30", L"1", file);
    WritePrivateProfileString(L"Snow", L"p9", L"109", file);
    WritePrivateProfileString(L"Snow", L"p31", L"10000", file);
    WritePrivateProfileString(L"Snow", L"p22", L"64", file);
    WritePrivateProfileString(L"Snow", L"p23", L"0", file);
    store.sync(s, false, file);
    verify(!s[AdaptiveFps] && s.targetFps(false, true) == 60 && s.targetFps(true, false) == 60,
           "upgrade starts at fixed 60");
    s[AdaptiveFps] = 1;
    verify(s.targetFps(false, false) == 25 && s.targetFps(true, false) == 64 &&
               s.targetFps(true, true) == 64,
           "adaptive preserves previous cap and battery preference");
    s[Battery] = 1;
    verify(s.targetFps(false, true) == 20 && s.targetFps(true, true) == 20,
           "optional adaptive battery cap");
    s[FixedFps] = 90;
    verify(s[Season] == Rain && s[Wind] == 109 && s[CrystalShare] == 100, "legacy keys and bounds");
    store.select(s, Autumn);
    s[Wind] = 62;
    store.select(s, Rain);
    store.sync(s, true, file);
    SeasonStore restored;
    Settings loaded;
    restored.sync(loaded, false, file);
    verify(loaded[AdaptiveFps] && loaded.targetFps(false, false) == 25 &&
               loaded.targetFps(true, true) == 20,
           "adaptive mode survives restart");
    loaded[AdaptiveFps] = 0;
    verify(loaded.targetFps(false, true) == 90 && loaded.targetFps(true, false) == 90,
           "independent fixed rate survives restart");
    bool rainOk = loaded[Wind] == 109;
    restored.select(loaded, Autumn);
    DeleteFile(file);
    verify(rainOk && loaded[Wind] == 62, "per-season controls survive restart");
    s[Rate] = 0;
    s[Melt] = 0;
    Simulation scene(s, {0, 0, 800, 620});
    Box roof{L"window", 100, 180, 320, 150, 2};
    scene.sync({roof, {L"floor", 0, 600, 800, 1, 0}});
    scene.setSeason(Rain);
    scene.deposit(scene.shelves[0], 260, 600);
    for (int i = 0; i < 90; i++)
        scene.advance(1. / 120);
    bool edgeOnly = true;
    for (auto &p : scene.dust)
        if (p.x > 102 && p.x < 418)
            edgeOnly = false;
    verify(edgeOnly && !scene.dust.empty() && abs(total(scene) - 600) < .1,
           "rim overflow retains water and drains only at edges");
    scene.clean(scene.shelves[0]);
    verify(abs(total(scene) - 600) < .1, "cleaning flushes pending drops");
    for (int id : {Autumn, Sakura, Dandelion}) {
        scene.setSeason(id);
        auto &shelf = scene.shelves[0];
        Particle sample{208, 180, 0, 0, .6f, 1.4f, 0, 0, 10, .75f};
        scene.deposit(shelf, 208, 10);
        litter::land(shelf, 208, sample);
        verify(shelf.litter[shelf.cell(208)].items[0].tint == .75f, "landing preserves particle identity");
        scene.dig(208, 180, 15, 1, true);
        verify(shelf.litter[shelf.cell(208)].count == 0 && abs(total(scene) - 10) < .01,
               "lifting removes resting silhouette without duplicating mass");
    }
    for (int i = 0; i < SeasonCount; i++) {
        SeasonPanel page{i};
        bool valid = true;
        int rows[7]{};
        for (int j = 0; j < N; j++)
            if (page.visible(j)) {
                valid &= ++rows[fields[j].page] <= 8;
                if (!page.options(j).empty())
                    valid &= page.options(j).size() == size_t(fields[j].hi + 1);
            }
        verify(valid && page.visible(Throw) == (i == Winter) && page.visible(PulseRate) == (i == Fireflies),
               "settings layout, keys and menus");
    }
    s[Rate] = 100;
    s[Count] = 6000;
    for (int i = 0; i < 2 * SeasonCount; i++) {
        scene.setSeason(i % SeasonCount);
        scene.advance(1.);
        verify(scene.airborne.size() == scene.targetCount() && scene.dust.size() <= 2048 &&
                   scene.marks.size() <= 96,
               "bounded seasonal pools");
    }
}
// Repeat season changes in one process so stale state cannot hide behind a fresh constructor.
int soakTest() {
    Settings cfg;
    cfg[Melt] = 0;
    Simulation sim(cfg, {0, 0, 1920, 1080});
    sim.rng.seed(317);
    sim.sync({{L"window", 350, 510, 620, 340, 2},
              {L"icon", 120, 140, 48, 48, 1},
              {L"floor", 0, 1040, 1920, 1, 0}});
    size_t maxDust = 0, maxMarks = 0;
    for (int k = 0; k < 60; k++) {
        sim.setSeason(k % SeasonCount);
        if (!sim.dust.empty() || !sim.marks.empty() || total(sim) != 0)
            return 1;
        for (int i = 0; i < 15; ++i) {
            sim.motion(380 + (i % 6) * 94, 507, .04f);
            sim.advance(1.);
            maxDust = max(maxDust, sim.dust.size());
            maxMarks = max(maxMarks, sim.marks.size());
            if (!isfinite(total(sim)) || sim.dust.size() > 2048 || sim.marks.size() > 96 ||
                sim.airborne.size() != sim.targetCount())
                return 2;
            for (auto &p : sim.airborne)
                if (!isfinite(p.x) || !isfinite(p.y))
                    return 3;
        }
    }
    printf("900 model seconds, 60 switches, %d steps, max secondary %zu, max marks %zu\n", sim.ticks,
           maxDust, maxMarks);
    return sim.ticks == 108000 ? 0 : 4;
}
int main(int argc, char **argv) {
    if (argc == 2 && string(argv[1]) == "--soak")
        return soakTest();
    if (argc == 2 && string(argv[1]) == "--shell")
        return shellTest();
    if (argc == 2 && string(argv[1]) == "--windows")
        return windowsTest();
    testRunEntry();
    testSeasons();
    {
        Settings options;
        Simulation scene(options, {0, 0, 1000, 900});
        Box win{L"active", 100, 100, 800, 600, 2}, back{L"icon", 200, 300, 48, 48, 1};
        for (int mode : {0, 1}) {
            options[Mode] = mode;
            options[WindowRoofs] = 1;
            scene.sync({win, back});
            scene.setSeason(1);
            scene.deposit(scene.shelves[0], 500, 40);
            verify(!scene.canSweep(500, 400) && !scene.at(500, 400, 8, true) && !scene.canSweep(500, 101),
                   "window client clicks pass through");
            verify(!scene.canSweep(255, 99) && scene.canSweep(500, 99), "only wet surface captures tools");
            options[WindowRoofs] = 0;
            scene.sync({win, back});
            verify(!scene.shelves[0].roof && !scene.shelves[1].visible[0] && !scene.landing(500, 90, 110),
                   "roof off retains occlusion");
        }
    }
    Settings cfg;
    cfg[Melt] = 0;
    Box floorBox{L"floor", 0, 600, 800, 1, 0}, icon{L"icon", 120, 200, 48, 48, 1};
    SurfaceSystem s(cfg, {0, 0, 800, 620});
    s.sync({icon, floorBox});
    s.deposit(s.shelves[0], 144, 60);
    for (int i = 0; i < 80; i++)
        s.settle(.025f);
    verify(abs(total(s) - 60) < .01 && s.shelves[0].heights[5] > 0, "slope and mass");
    s.sync({floorBox});
    verify(!s.dust.empty(), "release");
    for (int i = 0; i < 240; i++)
        s.stepParticles(1.f / 120);
    verify(abs(total(s) - 60) < .01 && s.dust.empty(), "collapse and redeposit");
    cfg[Rate] = 0;
    Simulation a(cfg, {0, 0, 800, 620});
    a.sync({floorBox});
    for (int i = 0; i < 200; i++)
        a.deposit(a.shelves[0], 4.f * i, 80);
    verify(a.winter.grab(100, 593), "grab");
    a.winter.drag(240, 590);
    verify(a.shelves[0].heights[40] < 1 && abs(total(a) + a.winter.balls[0].m - 16000) < .1,
           "track and mass");
    a.winter.drag(240, 350);
    a.winter.release(410, -350);
    a.advance(.2);
    verify(a.winter.balls[0].y < 350, "launch");
    for (int fps : {20, 30, 60, 144}) {
        Simulation b(cfg, {0, 0, 800, 620});
        b.sync({floorBox});
        b.winter.balls.push_back({240, 350, 200, 410, -350});
        for (int i = 0; i < fps; i++)
            b.advance(1. / fps);
        verify(b.ticks == 120 && abs(b.winter.balls[0].x - 620.5) < 2, "fixed dt");
    }
    Simulation c(cfg, {0, 0, 800, 620});
    c.sync({icon, floorBox});
    c.winter.balls.push_back({144, 263, 90, 0, -4500});
    c.advance(.025);
    verify(c.winter.balls.empty() && !c.shelves[0].stains.empty() && abs(total(c) - 90) < .02,
           "high speed icon and fragments");
    icon.x += 140;
    c.sync({icon, floorBox});
    verify(!c.shelves[0].stains.empty() && abs(total(c) - 90) < .02, "moving icon");
    c.clean(c.shelves[0]);
    verify(c.shelves[0].stains.empty() && abs(total(c) - 90) < .02, "clean");
    Simulation man(cfg, {0, 0, 800, 620});
    man.sync({floorBox});
    man.winter.balls = {{400, 570, 3251}, {400, 518, 1749}, {400, 481, 813}};
    man.advance(.5);
    verify(man.winter.balls[2].level == 3, "stack three balls");
    man.sync({});
    man.advance(.1);
    verify(man.winter.balls[2].level == 0, "lose support");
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
    Simulation empty(cfg, {0, 0, 800, 620});
    empty.sync({floorBox});
    empty.winter.balls.push_back({200, 300, 160});
    empty.winter.grab(200, 300);
    empty.winter.drag(605, 305);
    verify(empty.winter.balls[0].m == 160, "no growth on empty ground");
    empty.winter.release(0, 0);
    empty.winter.balls.push_back({520, 305, 160, 3500, 0});
    empty.advance(.025);
    verify(empty.winter.balls[0].vx > 0, "ball collision transfers momentum");
    // Symmetric slope diffusion after alternating sweeps.
    SurfaceSystem sym(cfg, {0, 0, 800, 620});
    sym.sync({floorBox});
    int midCell = 100;
    float midX = (midCell + .5f) * sym.shelves[0].pitch;
    sym.deposit(sym.shelves[0], midX, 120);
    for (int i = 0; i < 40; i++)
        sym.settle(.025f);
    float leftSum = 0, rightSum = 0;
    for (int d = 1; d <= 10; d++) {
        leftSum += sym.shelves[0].heights[midCell - d];
        rightSum += sym.shelves[0].heights[midCell + d];
    }
    verify(leftSum > 0 && abs(leftSum - rightSum) < .5f, "symmetric slope diffusion");
    // Edge shedding scales with dt and conserves mass.
    SurfaceSystem shedSmall(cfg, {0, 0, 800, 620}), shedBig(cfg, {0, 0, 800, 620});
    shedSmall.sync({icon, floorBox});
    shedBig.sync({icon, floorBox});
    shedSmall.shelves[0].heights[0] = 8;
    shedSmall.shelves[0].active = true;
    shedBig.shelves[0].heights[0] = 8;
    shedBig.shelves[0].active = true;
    float mBefore = total(shedBig);
    shedSmall.settle(.02f);
    shedBig.settle(.04f);
    verify(shedBig.shelves[0].heights[0] < shedSmall.shelves[0].heights[0] &&
               abs(total(shedBig) - mBefore) < .01f,
           "dt-scaled edge shedding");
    // Falling flakes are absorbed by the upper hemisphere of a ball.
    Settings catchCfg = cfg;
    catchCfg[Rate] = 100;
    catchCfg[Count] = 1;
    Simulation catchSim(catchCfg, {0, 0, 800, 620});
    catchSim.sync({floorBox});
    catchSim.winter.balls.push_back({400, 300, 500, 0, 0});
    catchSim.airborne.push_back({400, 295, 0, 20, .5f, 0, 0, 0, 0});
    catchSim.advance(1. / 120);
    verify(catchSim.winter.balls[0].m > 500, "snow absorbed by ball");
    // Ball falling past the bottom in a floorless gap bursts instead of teleporting to top.
    Simulation fallSim(cfg, {0, 0, 800, 620});
    fallSim.sync({{L"leftFloor", 0, 600, 300, 1, 0}});
    fallSim.winter.balls.push_back({500, 645, 200, 0, 100});
    fallSim.advance(.1);
    verify(fallSim.winter.balls.empty(), "ball below bottom bursts without wrap");
    // v0.2.0: small icon nudge shakes snow off.
    Simulation nudge(cfg, {0, 0, 800, 620});
    Box nIcon{L"nIcon", 100, 200, 48, 48, 1};
    nudge.sync({nIcon, floorBox});
    nudge.deposit(nudge.shelves[0], 124, 40);
    float nBefore = total(nudge);
    nIcon.x += 24;
    nudge.sync({nIcon, floorBox});
    verify(!nudge.dust.empty() && abs(total(nudge) - nBefore) < .02f, "small icon move sheds snow");
    // v0.2.0: floor occlusion only hides columns actually covered by a window.
    SurfaceSystem occ(cfg, {0, 0, 800, 620});
    occ.sync({floorBox});
    occ.deposit(occ.shelves[0], 200, 40);
    Box highWin{L"highWin", 150, 450, 100, 100, 2};
    occ.sync({highWin, floorBox});
    verify(occ.shelves[1].visible[50] == 1, "window above short drift keeps floor visible");
    Box lowWin{L"lowWin", 150, 560, 100, 60, 2};
    occ.sync({lowWin, floorBox});
    verify(occ.shelves[1].visible[50] == 0, "window overlapping floor hides drift");
    // v0.2.0: medium landing emits dust puff while conserving mass.
    Simulation puffSim(cfg, {0, 0, 800, 620});
    puffSim.sync({floorBox});
    puffSim.winter.balls.push_back({400, 580, 400, 0, 140});
    puffSim.advance(.1);
    float ballM = puffSim.winter.balls.empty() ? 0.f : puffSim.winter.balls[0].m;
    verify(!puffSim.dust.empty() && abs(total(puffSim) + ballM - 400) < .05f,
           "landing puff conserves mass");
    // Open window roofs accumulate snow, spill it when maximized, and ignore off-screen top roofs.
    SurfaceSystem roofSim(cfg, {0, 0, 800, 620});
    Box appWin{L"app", 120, 180, 400, 260, 2, true};
    roofSim.sync({appWin, floorBox});
    verify(roofSim.landing(250, 178, 183) == &roofSim.shelves[0], "snow lands on window roof");
    roofSim.deposit(roofSim.shelves[0], 250, 50);
    float roofMass = total(roofSim);
    appWin.y = 0;
    appWin.h = 600;
    appWin.roof = false;
    roofSim.sync({appWin, floorBox});
    verify(!roofSim.shelves[0].active && !roofSim.dust.empty() && abs(total(roofSim) - roofMass) < .02f &&
               roofSim.landing(250, -2, 3) == nullptr,
           "maximized window spills snow and stops catching off-screen");
    // Non-roof maximized window still occludes icons behind it without catching snow itself.
    Box backIcon{L"backIcon", 200, 200, 48, 48, 1, true};
    roofSim.sync({appWin, backIcon, floorBox});
    verify(!roofSim.shelves[1].visible[5] && roofSim.landing(224, 198, 204) == nullptr &&
               roofSim.landing(224, -2, 4) == nullptr,
           "maximized window still occludes behind it");
    // v0.3.0: carved tracks are stamped on dig and covered by fresh snow.
    Simulation trk(cfg, {0, 0, 800, 620});
    trk.sync({floorBox});
    for (int i = 0; i < 40; i++)
        trk.deposit(trk.shelves[0], 100 + 4.f * i, 40);
    trk.dig(180, 592, 16, .8f, false);
    int mid = trk.shelves[0].cell(180);
    float trkBefore = trk.shelves[0].track[mid];
    trk.deposit(trk.shelves[0], 180, 60);
    verify(trkBefore > .1f && trk.shelves[0].track[mid] < trkBefore,
           "tracks stamp on dig and fade under snow");
    // v0.3.0: enhanced burst spawns mixed splash types and conserves mass.
    Simulation splash(cfg, {0, 0, 800, 620});
    splash.sync({floorBox});
    Ball sb{300, 300, 400, 320, -80};
    splash.winter.burst(sb, 400);
    bool hasMist = false, hasChunk = false;
    for (auto &d : splash.dust) {
        if (d.type == 0)
            hasMist = true;
        if (d.type == 3)
            hasChunk = true;
    }
    verify(hasMist && hasChunk && !splash.marks.empty() && abs(total(splash) - 400) < .05f,
           "mixed splash burst and impact mark");
    // v0.3.0: big snowball shatters into smaller snowballs + dust conserving mass.
    Simulation sh(cfg, {0, 0, 800, 620});
    sh.sync({floorBox});
    sh.winter.balls.push_back({400, 560, 1800, 0, 800});
    sh.advance(.08);
    float remBallM = 0;
    for (auto &b : sh.winter.balls)
        remBallM += b.m;
    verify(sh.winter.balls.size() >= 2 && !sh.marks.empty() && abs(total(sh) + remBallM - 1800) < .2f,
           "big snowball shatters conserving mass");
    // v0.3.0: fast head-on collision splashes powder, adds mark, and conserves mass.
    Simulation midHit(cfg, {0, 0, 800, 620});
    midHit.sync({floorBox});
    midHit.winter.balls.push_back({380, 300, 1200, 1000, 0});
    midHit.winter.balls.push_back({425, 300, 1200, -1000, 0});
    midHit.advance(.04);
    float pairM = 0;
    for (auto &b : midHit.winter.balls)
        pairM += b.m;
    verify(!midHit.marks.empty() && !midHit.dust.empty() && abs(total(midHit) + pairM - 2400) < .2f,
           "fast ball collision splashes conserving mass");
    // v0.4.0: rain accumulates shallow self-leveling puddles, ripples, and splashes conserving mass.
    Settings sCfg = cfg;
    sCfg[Rate] = 100;
    sCfg[Count] = 120;
    sCfg[Melt] = 0;
    Simulation rainSim(sCfg, {0, 0, 800, 620});
    rainSim.sync({floorBox});
    rainSim.setSeason(1);
    rainSim.airborne.push_back({400, 595, 20, 900, .6f, 0, 0, 0, 9, .5f});
    rainSim.advance(.05);
    verify(!rainSim.marks.empty() && rainSim.shelves[0].active,
           "rain ripples and accumulates shallow puddle");
    rainSim.airborne.clear();
    rainSim.dust.clear();
    sCfg[Rate] = 0;
    for (int i = 0; i < 60; i++)
        rainSim.deposit(rainSim.shelves[0], 200 + 4.f * i, 12);
    float waterBefore = total(rainSim);
    rainSim.dig(300, 596, 22, 1.f, true);
    bool hasRealSplash = false;
    for (auto &d : rainSim.dust)
        if (d.type == 4 && d.aux > .5f)
            hasRealSplash = true;
    verify(hasRealSplash && abs(total(rainSim) - waterBefore) < .05f,
           "splashing water emits droplets and conserves mass");
    // v0.4.0: autumn leaves accumulate, cannot form snowballs, and scatter preserving mass.
    sCfg[Rate] = 100;
    Simulation autumnSim(sCfg, {0, 0, 800, 620});
    autumnSim.sync({floorBox});
    autumnSim.setSeason(2);
    verify(!autumnSim.airborne.empty() && autumnSim.airborne[0].type == 10, "autumn populates leaves");
    autumnSim.deposit(autumnSim.shelves[0], 200, 80);
    verify(!autumnSim.winter.grab(200, 596), "no white snowballs in autumn");
    float leafMass = total(autumnSim);
    autumnSim.clean(autumnSim.shelves[0]);
    bool hasLeafDust = false;
    for (auto &d : autumnSim.dust)
        if (d.type == 5)
            hasLeafDust = true;
    verify(hasLeafDust && abs(total(autumnSim) - leafMass) < .05f,
           "autumn leaves scatter and conserve mass");
    // v0.4.0: sakura petals accumulate and switching back to winter resets cleanly.
    autumnSim.setSeason(3);
    verify(!autumnSim.airborne.empty() && autumnSim.airborne[0].type == 11 && autumnSim.dust.empty() &&
               autumnSim.marks.empty() && !autumnSim.shelves[0].active,
           "season switch to sakura clears prior state");
    autumnSim.deposit(autumnSim.shelves[0], 300, 40);
    verify(autumnSim.shelves[0].active, "sakura accumulates petal carpet");
    // v0.4.0: dandelion fluff and fireflies populate and stay within bounds.
    autumnSim.setSeason(4);
    verify(!autumnSim.airborne.empty() && autumnSim.airborne[0].type == 12, "dandelion fluff populates");
    autumnSim.setSeason(5);
    verify(!autumnSim.airborne.empty() && autumnSim.airborne[0].type == 13, "fireflies populate");
    autumnSim.advance(.5);
    bool insideY = true;
    for (auto &f : autumnSim.airborne)
        if (f.y < 0 || f.y >= 620)
            insideY = false;
    verify(insideY && !autumnSim.shelves[0].active, "fireflies wrap inside screen without piling");
    autumnSim.setSeason(0);
    verify(!autumnSim.airborne.empty() && autumnSim.airborne[0].type <= 2, "switch back to winter cleanly");
}
