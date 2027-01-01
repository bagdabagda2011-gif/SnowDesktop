#pragma once
#include "windows/WindowsIntegration.h"
inline vector<Box> readIcons() {
    vector<Box> out;
    HWND list = iconsView();
    if (!list || !IsWindowVisible(list))
        return out;
    ComPtr<IShellWindows> shells;
    check(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&shells)));
    VARIANT loc{}, empty{};
    loc.vt = VT_I4;
    loc.lVal = CSIDL_DESKTOP;
    long handle{};
    ComPtr<IDispatch> disp;
    check(shells->FindWindowSW(&loc, &empty, SWC_DESKTOP, &handle, SWFO_NEEDDISPATCH, &disp));
    if (!disp)
        return out;
    ComPtr<IServiceProvider> provider;
    check(disp.As(&provider));
    ComPtr<IShellBrowser> browser;
    check(provider->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(&browser)));
    ComPtr<IShellView> view;
    check(browser->QueryActiveShellView(&view));
    ComPtr<IFolderView2> folder;
    check(view.As(&folder));
    int n = 0, size = 0;
    FOLDERVIEWMODE mode;
    POINT spacing{};
    check(folder->GetViewModeAndIconSize(&mode, &size));
    check(folder->GetSpacing(&spacing));
    check(folder->ItemCount(SVGIO_ALLVIEW, &n));
    ComPtr<IShellFolder> parent;
    check(folder->GetFolder(IID_PPV_ARGS(&parent)));
    for (int i = 0; i < n; ++i) {
        PITEMID_CHILD item{};
        if (FAILED(folder->Item(i, &item)) || !item)
            continue;
        POINT p{};
        STRRET name{};
        wchar_t buf[2048]{};
        if (SUCCEEDED(folder->GetItemPosition(item, &p)) &&
            SUCCEEDED(parent->GetDisplayNameOf(item, SHGDN_FORPARSING, &name)) &&
            SUCCEEDED(StrRetToBufW(&name, item, buf, 2048))) {
            ClientToScreen(list, &p);
            float d = GetDpiForWindow(list) / 96.f;
            // IFolderView returns the left edge of the image in the desktop view.
            out.push_back({buf, float(p.x), p.y + 6 * d, float(size), float(size), 1});
        }
        CoTaskMemFree(item);
    }
    return out;
}
