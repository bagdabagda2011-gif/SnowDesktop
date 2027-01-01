#pragma once
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <exdisp.h>
#include <shlguid.h>
#include <dwmapi.h>
#include <wrl/client.h>
#include <dcomp.h>
#include <d3d11_1.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cstdio>
#include <chrono>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
using namespace std;
inline void check(HRESULT hr) {
    if (FAILED(hr))
        throw hr;
}
inline HWND shellHost() {
    HWND root = nullptr;
    while ((root = FindWindowEx(nullptr, root, nullptr, nullptr))) {
        if (FindWindowEx(root, nullptr, L"SHELLDLL_DefView", nullptr))
            return root;
    }
    return GetShellWindow();
}
inline HWND iconsView() {
    auto view = FindWindowEx(shellHost(), nullptr, L"SHELLDLL_DefView", nullptr);
    return view ? FindWindowEx(view, nullptr, L"SysListView32", nullptr) : nullptr;
}
struct Box {
    wstring id;
    float x, y, w, h;
    int kind;
    bool roof = true;
};
