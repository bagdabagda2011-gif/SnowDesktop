// Offscreen QA. Never reads desktop pixels or registers input hooks.
#include "physics/Simulation.h"
#include "ui/Panel.h"
#include <psapi.h>
#include <fstream>

static void savePanel(Settings &cfg, int page) {
    Panel p{nullptr, nullptr, cfg};
    p.page = page;
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    auto &header = info.bmiHeader;
    header.biSize = sizeof header;
    header.biWidth = 828;
    header.biHeight = -612;
    header.biPlanes = 1;
    header.biBitCount = 32;
    void *pixels{};
    auto bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bmp)
        throw E_FAIL;
    auto old = SelectObject(dc, bmp);
    p.paint(nullptr, dc);
    GdiFlush();
    ofstream output("qa/panel-" + to_string(cfg[Season]) + "-" + to_string(page) + ".bgra", ios::binary);
    output.write((char *)pixels, 828 * 612 * 4);
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    if (!output)
        throw E_FAIL;
}
static void capture(Renderer &r, int id, int frame = -1) {
    bool clip = frame >= 0;
    ComPtr<ID3D11Texture2D> src, copy;
    check(r.swap->GetBuffer(0, IID_PPV_ARGS(&src)));
    D3D11_TEXTURE2D_DESC desc;
    src->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    check(r.device->CreateTexture2D(&desc, nullptr, &copy));
    r.ctx->CopyResource(copy.Get(), src.Get());
    D3D11_MAPPED_SUBRESOURCE map{};
    check(r.ctx->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &map));
    ofstream file(string(clip ? "qa/clip-" : "qa/season-") + to_string(id) + ".bgra",
                  ios::binary | (frame > 0 ? ios::app : ios::trunc));
    for (int j = clip ? 500 : 0; j < (clip ? 820 : r.h); j++)
        file.write((char *)map.pData + j * map.RowPitch + (clip ? 680 * 4 : 0), 4 * (clip ? 560 : r.w));
    r.ctx->Unmap(copy.Get(), 0);
    if (!file)
        throw E_FAIL;
}
static double cpuTime() {
    FILETIME started{}, ended{}, kernel{}, user{};
    GetProcessTimes(GetCurrentProcess(), &started, &ended, &kernel, &user);
    auto seconds = [](FILETIME t) {
        return (double(t.dwHighDateTime) * 4294967296. + t.dwLowDateTime) * 1e-7;
    };
    return seconds(kernel) + seconds(user);
}
static void measure(Simulation &s, Renderer &r, bool active, bool battery = false) {
    const int fps = s.cfg.targetFps(active, battery);
    using namespace chrono;
    using Clock = steady_clock;
    HANDLE timer =
        CreateWaitableTimerEx(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    auto start = Clock::now(), previousFrame = start;
    int frames = 0;
    double elapsed = 0;
    double cpu = cpuTime();
    while (elapsed < 4) {
        auto now = Clock::now();
        double dt = duration<double>(now - previousFrame).count();
        previousFrame = now;
        if (active)
            s.motion(960 + 390 * sinf(float(elapsed) * 4), 620 + 25 * cosf(float(elapsed) * 3), float(dt));
        s.advance(min(.15, dt));
        s.draw(r);
        r.present(false);
        r.ctx->Flush();
        frames++;
        double remain = double(frames) / fps - duration<double>(Clock::now() - start).count();
        if (remain > 0) {
            LARGE_INTEGER due{};
            due.QuadPart = -max(1LL, LONGLONG(remain * 1e7));
            if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                WaitForSingleObject(timer, 100);
            else
                Sleep(DWORD(ceil(remain * 1000)));
        }
        elapsed = duration<double>(Clock::now() - start).count();
    }
    if (timer)
        CloseHandle(timer);
    PROCESS_MEMORY_COUNTERS_EX mem{};
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&mem, sizeof mem);
    printf("%d,%d,%.1f,%.2f,%.1f,%.1f,%zu,%zu\n", s.cfg[Season], fps, frames / elapsed,
           (cpuTime() - cpu) * 100 / elapsed / GetActiveProcessorCount(ALL_PROCESSOR_GROUPS),
           mem.WorkingSetSize / 1048576., mem.PrivateUsage / 1048576., s.airborne.size(), s.dust.size());
    fflush(stdout);
}
int main(int argc, char **argv) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASS wc{};
    wc.lpfnWndProc = DefWindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"SnowLayer";
    if (!RegisterClass(&wc))
        return 1;
    bool motion = argc > 1 && string(argv[1]) == "--motion";
    bool bench = argc > 1 && string(argv[1]) == "--bench";
    try {
        fs::create_directories("qa");
        RECT bounds{0, 0, 1920, 1080};
        Renderer r;
        r.setup(bounds, false, false);
        if (argc > 1 && string(argv[1]) == "--pacing") {
            Settings cfg;
            Simulation s(cfg, bounds);
            s.sync({{L"floor", 0, 1032, 1920, 1, 0}});
            s.setSeason(Winter);
            savePanel(cfg, 5);
            puts("fixed idle, fixed active, adaptive idle, adaptive battery");
            measure(s, r, false);
            measure(s, r, true);
            cfg[AdaptiveFps] = 1;
            cfg[Season] = Rain;
            savePanel(cfg, 5);
            s.setSeason(Winter);
            measure(s, r, false);
            measure(s, r, false, true);
            return 0;
        }
        if (bench)
            puts("season,target,fps,cpu_pct,working_MiB,private_MiB,primary,secondary");
        for (int i = 0; i < SeasonCount; i++) {
            Settings cfg;
            Simulation s(cfg, bounds);
            s.rng.seed(25);
            s.sync({{L"window", 760, 630, 400, 250, 2}, {L"floor", 0, 1032, 1920, 1, 0}});
            s.setSeason(i);
            s.advance(bench ? 6. : (i == Rain ? 90. : 36.));
            s.draw(r);
            r.present(false);
            if (motion) {
                for (int frame = 0; frame < 80; frame++) {
                    if (frame >= 30 && frame <= 50)
                        s.motion(740 + (frame - 30) * 22, 621 + 6 * sinf(frame * .65f), .05f);
                    s.advance(.05);
                    s.draw(r);
                    r.present(false);
                    capture(r, i, frame);
                }
            } else if (bench) {
                measure(s, r, false);
                measure(s, r, true);
            } else {
                capture(r, i);
                for (int page : {0, 2, 3, 4})
                    savePanel(cfg, page);
            }
            check(r.device->GetDeviceRemovedReason());
        }
        return 0;
    } catch (...) {
        return 1;
    }
}
