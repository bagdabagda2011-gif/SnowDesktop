#pragma once
#include "Embedded.h"
#include "graphics/SpriteKinds.h"
#include "graphics/DesktopOverlay.h"
#include <cmath>
struct Sprite {
    float x, y, w, h, kind, a, angle, seed, u, v, l, r;
};
struct Renderer : DesktopOverlay {
    vector<Sprite> batch;
    ComPtr<ID3D11Buffer> buffer, screenCB;
    ComPtr<ID3D11ShaderResourceView> srv;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11BlendState> blend;
    float season = 0, simTime = 0;
    inline static ComPtr<ID3DBlob> vsBlob, psBlob;
    void setup(RECT bounds, bool top, bool show = true) {
        init(bounds, top, show);
        if (!vsBlob || !psBlob) {
            auto compile = [&](const char *entry, const char *profile) {
                ComPtr<ID3DBlob> code, errors;
                HRESULT hr = D3DCompile(shaderSource, sizeof(shaderSource) - 1, nullptr, nullptr, nullptr,
                                        entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
                if (FAILED(hr) && errors)
                    fprintf(stderr, "%s", (char *)errors->GetBufferPointer());
                check(hr);
                return code;
            };
            vsBlob = compile("vertex", "vs_5_0");
            psBlob = compile("pixel", "ps_5_0");
        }
        check(
            device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &vs));
        check(device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &ps));
        float screenData[4]{float(w), float(h), season, simTime};
        D3D11_BUFFER_DESC cbDesc{};
        cbDesc.ByteWidth = sizeof(screenData);
        cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.Usage = D3D11_USAGE_DYNAMIC;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        D3D11_SUBRESOURCE_DATA cbInit{screenData};
        check(device->CreateBuffer(&cbDesc, &cbInit, &screenCB));
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = sizeof(Sprite) * 65536;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        check(device->CreateBuffer(&desc, nullptr, &buffer));
        D3D11_SHADER_RESOURCE_VIEW_DESC sd{};
        sd.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
        sd.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        sd.Buffer.NumElements = desc.ByteWidth / 16;
        check(device->CreateShaderResourceView(buffer.Get(), &sd, &srv));
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0] = {TRUE,
                              D3D11_BLEND_ONE,
                              D3D11_BLEND_INV_SRC_ALPHA,
                              D3D11_BLEND_OP_ADD,
                              D3D11_BLEND_ONE,
                              D3D11_BLEND_INV_SRC_ALPHA,
                              D3D11_BLEND_OP_ADD,
                              15};
        check(device->CreateBlendState(&bd, &blend));
        batch.reserve(16000);
    }
    void add(float X, float Y, float rx, float ry, float k, float alpha = 1, float angle = 0,
             float seed = 0, float u = 0, float v = 0, float l = 0, float r = 0) {
        if (batch.size() < 65536)
            batch.push_back({X - x, Y - y, rx, ry, k, alpha, angle, seed, u, v, l, r});
    }
    void present(bool show = true) {
        auto c = ctx.Get();
        float clear[4]{};
        c->ClearRenderTargetView(rtv.Get(), clear);
        c->OMSetRenderTargets(1, rtv.GetAddressOf(), nullptr);
        D3D11_VIEWPORT vp{0, 0, float(w), float(h), 0, 1};
        c->RSSetViewports(1, &vp);
        c->OMSetBlendState(blend.Get(), nullptr, ~0u);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        D3D11_MAPPED_SUBRESOURCE cbMap;
        check(c->Map(screenCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &cbMap));
        float screenData[4]{float(w), float(h), season, simTime};
        memcpy(cbMap.pData, screenData, sizeof(screenData));
        c->Unmap(screenCB.Get(), 0);
        c->VSSetShader(vs.Get(), nullptr, 0);
        c->VSSetConstantBuffers(0, 1, screenCB.GetAddressOf());
        c->PSSetShader(ps.Get(), nullptr, 0);
        c->PSSetConstantBuffers(0, 1, screenCB.GetAddressOf());
        if (!batch.empty()) {
            D3D11_MAPPED_SUBRESOURCE m;
            check(c->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m));
            memcpy(m.pData, batch.data(), batch.size() * sizeof(Sprite));
            c->Unmap(buffer.Get(), 0);
            c->VSSetShaderResources(0, 1, srv.GetAddressOf());
            c->DrawInstanced(4, batch.size(), 0, 0);
            batch.clear();
        }
        if (show)
            check(swap->Present(0, 0));
    }
};
