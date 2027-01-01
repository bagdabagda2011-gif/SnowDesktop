// Optional deterministic visual review. Captures only our render target.
#include "physics/Simulation.h"
int main() {
    WNDCLASS wc{};
    wc.lpfnWndProc = DefWindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"SnowLayer";
    RegisterClass(&wc);
    try {
        Settings cfg;
        cfg[Count] = 180;
        cfg[Melt] = 0;
        RECT bounds{0, 0, 640, 360};
        Renderer r;
        r.setup(bounds, false);
        ShowWindow(r.hwnd, SW_HIDE);
        Simulation sim(cfg, bounds);
        sim.rng.seed(25);
        sim.sync({{L"test", 0, 338, 640, 1, 0}});
        for (int i = 0; i < 160; i++)
            sim.deposit(sim.shelves[0], 4 * i, 4 * (21 + 6 * sinf(i * .14f)));
        sim.winter.balls = {{522, 285, 3251}, {522, 233, 1749}, {522, 196, 813}};
        ComPtr<ID3D11Texture2D> src, staging;
        check(r.swap->GetBuffer(0, IID_PPV_ARGS(&src)));
        D3D11_TEXTURE2D_DESC desc;
        src->GetDesc(&desc);
        desc.Usage = D3D11_USAGE_STAGING;
        desc.BindFlags = 0;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        desc.MiscFlags = 0;
        check(r.device->CreateTexture2D(&desc, nullptr, &staging));
        FILE *f = nullptr;
        if (fopen_s(&f, "qa/frames.bgra", "wb"))
            return 2;
        for (int i = 0; i < 150; i++) {
            if (i == 15)
                sim.winter.grab(56, 330);
            if (i >= 15 && i <= 54)
                sim.winter.drag(56 + 3 * (i - 15), 330);
            if (i > 54 && i <= 65)
                sim.winter.drag(173 + 3 * (i - 54), 330 - 9 * (i - 54));
            if (i == 65)
                sim.winter.release(427, -474);
            sim.advance(1. / 30);
            sim.draw(r);
            r.present(false);
            r.ctx->CopyResource(staging.Get(), src.Get());
            D3D11_MAPPED_SUBRESOURCE map;
            check(r.ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &map));
            for (int j = 0; j < 360; j++)
                fwrite((BYTE *)map.pData + j * map.RowPitch, 4, 640, f);
            r.ctx->Unmap(staging.Get(), 0);
        }
        fclose(f);
        return 0;
    } catch (HRESULT hr) {
        printf("Graphics %lx", hr);
        return 1;
    }
}
