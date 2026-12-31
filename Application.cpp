#include "DesktopIconTracker.h"
#include "SnowAccumulation.h"
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitialize(nullptr);
 FILE*f;freopen_s(&f,"probe.log","w",stderr);
 try{
 WNDCLASS wc{};wc.lpfnWndProc=DefWindowProc;wc.hInstance=inst;wc.lpszClassName=L"SnowLayer";RegisterClass(&wc);
 RECT bounds{0,0,1920,1080};Settings cfg;Renderer r;r.setup(bounds,false);
 SnowAccumulation sim(cfg,bounds);auto icons=readIcons();icons.push_back({L"floor",0,1032,1920,1,0});sim.sync(icons);sim.populate();
 for(int i=0;i<2400;i++){sim.snowfall(1.f/120);if(i%4==0)sim.settle(1.f/30);}
 for(int i=0;i<120;i++){MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE))DispatchMessage(&msg);
 for(int j=0;j<4;j++){sim.snowfall(1.f/120);}sim.settle(1.f/30);sim.drifts(r);
 sim.flakes(r,0);r.present();Sleep(30);}
 }catch(HRESULT hr){fprintf(stderr,"error %lx",hr);}
 CoUninitialize();return 0;
}
