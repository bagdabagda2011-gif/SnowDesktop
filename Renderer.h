#pragma once
#include "DesktopOverlay.h"
#include <cmath>
struct Sprite {
    float x, y, w, h, kind, a, angle, seed, u, v, l, r;
};
struct Renderer : DesktopOverlay {
    vector<Sprite> batch;
    ComPtr<ID3D11Buffer> buffer;
    ComPtr<ID3D11ShaderResourceView> srv;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11BlendState> blend;
    void setup(RECT bounds, bool top, bool show = true) {
        init(bounds, top, show);
        string source =
            "static const float2 screen=float2(" + to_string(w) + "," + to_string(h) + ");" + R"(
 Buffer<float4> data:register(t0);
 struct V{float4 pos:SV_POSITION;float2 uv:TEXCOORD0;nointerpolation float4 p:TEXCOORD1;nointerpolation float4 s:TEXCOORD2;};
 V vertex(uint i:SV_VertexID,uint n:SV_InstanceID){
 V o;float4 rect=data[n*3];o.p=data[n*3+1];o.s=data[n*3+2];
 o.uv=float2(i&1,i>>1)*2-1;
 float2 xy=rect.xy+o.uv*rect.zw;
 o.pos=float4(xy/screen*float2(2,-2)+float2(-1,1),0,1);return o;}
 float noise(float2 v){float3 p=frac(v.xyx*.1031);p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
 float branch(float2 p,float start,float len){
 p.x-=start;return length(p-clamp(dot(p,float2(.8,.6)),0,len)*float2(.8,.6));}
 float4 pixel(V i):SV_Target{
 float2 p=i.uv;float k=i.p.x,a=i.p.y,t=i.p.z,b=i.p.w;
 float d=length(p);float3 c=float3(.94,.975,1);
 float g=noise(floor(i.pos.xy));
 if(k==0){a*=1-smoothstep(.12,1,d);}
 else if(k==1){
 float q=abs(frac((atan2(p.y,p.x)+t)*.95493+.5)-.5)*1.0472;
 float2 f=float2(cos(q),sin(q))*d;
 float z=min(length(f-float2(min(.9,f.x),0)),min(branch(f,.45+b*.12,.29),branch(f,.22,.17+b*.09)));
 a*=.23*(1-smoothstep(0,1,d))+.77*(1-smoothstep(.018,.065+i.s.x,z));}
 else if(k==2){a*=(1-smoothstep(.06,.98,d+.065*sin(5*atan2(p.y,p.x)+t)))*(.91+.09*g);}
 else if(k==3){
 float h=lerp(i.s.x,i.s.y,p.x*.5+.5);
 float depth=i.pos.y-i.s.z+h;
 a*=saturate(depth+g*.7)*saturate(i.s.z-i.pos.y+1);
 c=lerp(float3(.59,.71,.83),float3(.89,.94,1),saturate(1-depth/max(2,h)));
 c+=.11*exp(-depth*.32)+.058*(g-.5);}
 else if(k==4||k==5){
 float angle=atan2(p.y,p.x)+t;
 d+=sin(angle*7+b)*.019+sin(angle*13)*.012;
 if(k==5)d+=.094*cos(5*angle+b)+.07*sin(9*angle);
 float3 n=float3(p,sqrt(saturate(1-d*d)));
 float light=saturate(dot(n,float3(-.41,-.62,.66)));
 float2 q=float2(cos(t),sin(t));
 float grain=noise(floor(float2(dot(p,q),dot(p,float2(-q.y,q.x)))*24));
 c=lerp(float3(.54,.68,.82),float3(1,1,1),.19+.81*light)+.08*(grain-.5)+.07*(g-.5);
 a*=1-smoothstep(k==5?.76:.91,k==5?.84:.98,d);}
 else{c=i.s.xyz;a*=1-smoothstep(.78,1,d);}
 return float4(c*a,a);}
 )";
        auto compile = [&](const char *entry, const char *profile) {
            ComPtr<ID3DBlob> code, errors;
            HRESULT hr = D3DCompile(source.data(), source.size(), nullptr, nullptr, nullptr, entry, profile,
                                    D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
            if (FAILED(hr) && errors)
                fprintf(stderr, "%s", (char *)errors->GetBufferPointer());
            check(hr);
            return code;
        };
        auto v = compile("vertex", "vs_5_0"), p = compile("pixel", "ps_5_0");
        check(device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs));
        check(device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps));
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
             float seed = 0, float u = 0, float v = 0, float l = 0) {
        if (batch.size() < 65536)
            batch.push_back({X - x, Y - y, rx, ry, k, alpha, angle, seed, u, v, l, 0});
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
        c->VSSetShader(vs.Get(), nullptr, 0);
        c->PSSetShader(ps.Get(), nullptr, 0);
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
