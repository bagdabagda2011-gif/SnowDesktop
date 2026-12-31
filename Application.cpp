#include "WindowTracker.h"
#include "SnowSimulation.h"
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitialize(nullptr);
 FILE*f;freopen_s(&f,"probe.log","w",stderr);
 try{
 WNDCLASS wc{};wc.lpfnWndProc=DefWindowProc;wc.hInstance=inst;wc.lpszClassName=L"SnowLayer";RegisterClass(&wc);
 RECT bounds{0,0,1920,1080};Settings cfg;Renderer r;r.setup(bounds,false);
 SnowSimulation sim(cfg,bounds);WindowTracker tracker;tracker.reset(cfg);auto icons=tracker.scan(true);fprintf(stderr,"windows %zu\n",count_if(icons.begin(),icons.end(),[](auto& b){return b.kind==2;}));for(auto& o:icons)fprintf(stderr,"%d %d %.9ls\n",int(o.x),int(o.y),o.id.starts_with(L"::")?o.id.c_str():L"-");sim.sync(icons);sim.populate();
 for(int i=0;i<2400;i++){sim.snowfall(1.f/120);if(i%4==0)sim.settle(1.f/30);}
 for(auto& b:icons)if(b.x==icons[0].x&&b.y==icons[0].y){
 fprintf(stderr,"bin %.0f %.0f\n",b.x,b.y);fflush(stderr);
 sim.balls.push_back({b.x+24,b.y+77,970,0,-630});}
 for(int i=0;i<120;i++){MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE))DispatchMessage(&msg);
 sim.advance(1./30);sim.draw(r);r.present();Sleep(30);}
 }catch(HRESULT hr){fprintf(stderr,"error %lx",hr);}
 CoUninitialize();return 0;
}

