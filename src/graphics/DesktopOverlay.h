#pragma once
#include "windows/WindowsIntegration.h"
struct DesktopOverlay {
    HWND hwnd{};
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<IDCompositionDevice> comp;
    ComPtr<IDCompositionTarget> target;
    ComPtr<IDCompositionVisual> visual;
    ComPtr<ID3D11RenderTargetView> rtv;
    int x, y, w, h;
    void order(bool top) {
        HWND host = shellHost();
        if (!top && (GetWindowLongPtr(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST))
            SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        HWND after = top ? HWND_TOPMOST : GetWindow(host, GW_HWNDPREV);
        if (after != hwnd)
            SetWindowPos(hwnd, after, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOOWNERZORDER);
        if (!IsWindowVisible(hwnd))
            ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    }
    void init(RECT r, bool top = false, bool show = true) {
        x = r.left;
        y = r.top;
        w = r.right - x;
        h = r.bottom - y;
        hwnd = CreateWindowEx(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_LAYERED |
                                  WS_EX_NOREDIRECTIONBITMAP,
                              L"SnowLayer", L"", WS_POPUP, x, y, w, h, nullptr, nullptr,
                              GetModuleHandle(nullptr), nullptr);
        if (!hwnd)
            throw HRESULT_FROM_WIN32(GetLastError());
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
        ComPtr<IDXGIFactory6> factory;
        check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
        ComPtr<IDXGIAdapter1> adapter;
        factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_MINIMUM_POWER, IID_PPV_ARGS(&adapter));
        check(D3D11CreateDevice(adapter.Get(), adapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE,
                                nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                                &device, nullptr, &ctx));
        if (adapter) {
            DXGI_ADAPTER_DESC1 info{};
            adapter->GetDesc1(&info);
            fprintf(stderr, "GPU %ls %d x %d\n", info.Description, w, h);
            fflush(stderr);
        }
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width = w;
        desc.Height = h;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        check(factory->CreateSwapChainForComposition(device.Get(), &desc, nullptr, &swap));
        ComPtr<ID3D11Texture2D> tex;
        check(swap->GetBuffer(0, IID_PPV_ARGS(&tex)));
        check(device->CreateRenderTargetView(tex.Get(), nullptr, &rtv));
        ComPtr<IDXGIDevice> dx;
        check(device.As(&dx));
        check(DCompositionCreateDevice(dx.Get(), IID_PPV_ARGS(&comp)));
        check(comp->CreateTargetForHwnd(hwnd, TRUE, &target));
        check(comp->CreateVisual(&visual));
        check(visual->SetContent(swap.Get()));
        check(target->SetRoot(visual.Get()));
        check(comp->Commit());
        if (show)
            order(top);
    }
    ~DesktopOverlay() {
        if (hwnd)
            DestroyWindow(hwnd);
    }
};
