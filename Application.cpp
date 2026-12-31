#include "DesktopIconTracker.h"
#include "ParticleSystem.h"
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitialize(nullptr);
 FILE*f;freopen_s(&f,"probe.log","w",stderr);
 try{
 WNDCLASS wc{};wc.lpfnWndProc=DefWindowProc;wc.hInstance=inst;wc.lpszClassName=L"SnowLayer";RegisterClass(&wc);
 RECT bounds{0,0,1920,1080};Settings cfg;Renderer r;r.setup(bounds,false);
 ParticleSystem sim(cfg,bounds);sim.populate();
 for(int i=0;i<120;i++){MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE))DispatchMessage(&msg);
 for(int j=0;j<4;j++){sim.weather(1.f/120);for(auto& p:sim.snow)sim.fall(p,1.f/120);}
 sim.flakes(r,0);r.present();Sleep(30);}
 }catch(HRESULT hr){fprintf(stderr,"error %lx",hr);}
 CoUninitialize();return 0;
}
