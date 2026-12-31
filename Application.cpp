#include "DesktopIconTracker.h"
#include "DesktopOverlay.h"
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitialize(nullptr);
 FILE*f;freopen_s(&f,"probe.log","w",stdout);
 try{
 WNDCLASS wc{};wc.lpfnWndProc=DefWindowProc;wc.hInstance=inst;wc.lpszClassName=L"SnowLayer";RegisterClass(&wc);
 auto icons=readIcons(true);printf("icons %zu\n",icons.size());
 DesktopOverlay s;s.init({0,0,1920,1080});
 printf("above shell %d\n",GetWindow(shellHost(),GW_HWNDPREV)==s.hwnd);
 ComPtr<ID3D11DeviceContext1> ctx;s.ctx.As(&ctx);
 float clear[4]{},white[4]{.7,.9,1,1};ctx->ClearRenderTargetView(s.rtv.Get(),clear);
 for(auto& b:icons){RECT rect{long(b.x),long(b.y),long(b.x+b.w),long(b.y+6)};ctx->ClearView(s.rtv.Get(),white,&rect,1);}
 check(s.swap->Present(1,0));fflush(stdout);Sleep(3500);
 }catch(HRESULT hr){printf("error %lx",hr);}
 CoUninitialize();return 0;
}
