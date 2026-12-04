#include <windows.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <dcomp.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include "blossom.hpp"
#include <chrono>
#include <thread>
#include <cstring>
#include <cwchar>
#include <vector>

// Standalone UI host. Nothing hooks or renders into another application.
// GPU composition is the normal path; the layered-window CPU path is only a fallback.
// A bounded window region keeps clicks outside the interface available to the desktop.
namespace {
ID3D11Device* device=nullptr;
ID3D11DeviceContext* context=nullptr;
ID3D11Texture2D *surface=nullptr,*readback=nullptr;
ID3D11RenderTargetView* target=nullptr;
HDC memoryDC=nullptr;
HBITMAP bitmap=nullptr;
HGDIOBJ oldBitmap=nullptr;
void* pixels=nullptr;
UINT width=0,height=0,nextW=0,nextH=0;
IDXGISwapChain1* swapChain=nullptr;
IDCompositionDevice* composition=nullptr;
IDCompositionTarget* compositionTarget=nullptr;
IDCompositionVisual* visual=nullptr;
bool gpuComposition=false;
std::vector<blossom::SurfaceRegion> lastRegions;
template<class T> void release(T*& p){if(p){p->Release();p=nullptr;}}
void releaseComposition(){
 if(context)context->OMSetRenderTargets(0,nullptr,nullptr);
 release(target);release(visual);release(compositionTarget);release(composition);release(swapChain);
 gpuComposition=false;width=height=0;lastRegions.clear();
}
bool makeSwapTarget(){
 ID3D11Texture2D* back=nullptr;
 if(FAILED(swapChain->GetBuffer(0,IID_PPV_ARGS(&back))))return false;
 HRESULT hr=device->CreateRenderTargetView(back,nullptr,&target);release(back);return SUCCEEDED(hr);
}
bool createComposition(HWND hwnd,UINT w,UINT h){
 IDXGIDevice* dxgi=nullptr;IDXGIAdapter* adapter=nullptr;IDXGIFactory2* factory=nullptr;
 HRESULT hr=device->QueryInterface(IID_PPV_ARGS(&dxgi));
 if(SUCCEEDED(hr))hr=dxgi->GetAdapter(&adapter);
 if(SUCCEEDED(hr))hr=adapter->GetParent(IID_PPV_ARGS(&factory));
 DXGI_SWAP_CHAIN_DESC1 desc{};desc.Width=w;desc.Height=h;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=2;desc.Scaling=DXGI_SCALING_STRETCH;desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
 if(SUCCEEDED(hr))hr=factory->CreateSwapChainForComposition(device,&desc,nullptr,&swapChain);
 if(SUCCEEDED(hr))hr=DCompositionCreateDevice(dxgi,IID_PPV_ARGS(&composition));
 if(SUCCEEDED(hr))hr=composition->CreateTargetForHwnd(hwnd,TRUE,&compositionTarget);
 if(SUCCEEDED(hr))hr=composition->CreateVisual(&visual);
 if(SUCCEEDED(hr))hr=visual->SetContent(swapChain);
 if(SUCCEEDED(hr))hr=compositionTarget->SetRoot(visual);
 if(SUCCEEDED(hr))hr=composition->Commit();
 release(factory);release(adapter);release(dxgi);
 if(FAILED(hr)||!makeSwapTarget()){releaseComposition();return false;}
 IDXGIDevice1* pacing=nullptr;if(SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&pacing)))){pacing->SetMaximumFrameLatency(1);release(pacing);}
 gpuComposition=true;width=w;height=h;return true;
}
bool resizeComposition(UINT w,UINT h){
 context->OMSetRenderTargets(0,nullptr,nullptr);release(target);
 if(FAILED(swapChain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0))||!makeSwapTarget())return false;
 width=w;height=h;return true;
}
bool updateRegions(HWND hwnd,const std::vector<blossom::SurfaceRegion>& regions){
 if(regions==lastRegions)return true;
 HRGN combined=CreateRectRgn(0,0,0,0);if(!combined)return false;
 for(auto& r:regions){HRGN part=CreateRectRgn(r.x,r.y,r.x+r.w,r.y+r.h);if(!part||CombineRgn(combined,combined,part,RGN_OR)==ERROR){if(part)DeleteObject(part);DeleteObject(combined);return false;}DeleteObject(part);}
 if(!SetWindowRgn(hwnd,combined,FALSE)){DeleteObject(combined);return false;} // Windows owns the region on success
 lastRegions=regions;return true;
}

void releaseSurface(){
 if(context)context->OMSetRenderTargets(0,nullptr,nullptr);
 if(target){target->Release();target=nullptr;}
 if(surface){surface->Release();surface=nullptr;}
 if(readback){readback->Release();readback=nullptr;}
 if(memoryDC&&oldBitmap)SelectObject(memoryDC,oldBitmap);
 if(bitmap)DeleteObject(bitmap);
 if(memoryDC)DeleteDC(memoryDC);
 memoryDC=nullptr;bitmap=nullptr;oldBitmap=nullptr;pixels=nullptr;width=height=0;
}
void cleanup(){releaseComposition();releaseSurface();if(context){context->Release();context=nullptr;}if(device){device->Release();device=nullptr;}}
bool initDevice(bool software=false){
 const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0};
 auto make=[&](D3D_DRIVER_TYPE type){return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,2,D3D11_SDK_VERSION,&device,nullptr,&context);};
 if(!software&&SUCCEEDED(make(D3D_DRIVER_TYPE_HARDWARE)))return true;
 return SUCCEEDED(make(D3D_DRIVER_TYPE_WARP));
}
bool createSurface(UINT w,UINT h,bool dib=true){
 if(!w||!h)return false;releaseSurface();
 D3D11_TEXTURE2D_DESC desc{};
 desc.Width=w;desc.Height=h;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
 desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
 if(FAILED(device->CreateTexture2D(&desc,nullptr,&surface))||FAILED(device->CreateRenderTargetView(surface,nullptr,&target)))return false;
 desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
 if(FAILED(device->CreateTexture2D(&desc,nullptr,&readback)))return false;
 if(dib){
   BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
   info.bmiHeader.biWidth=static_cast<LONG>(w);info.bmiHeader.biHeight=-static_cast<LONG>(h);
   info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
   memoryDC=CreateCompatibleDC(nullptr);
   if(!memoryDC)return false;
   bitmap=CreateDIBSection(memoryDC,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
   if(!bitmap||!pixels)return false;
   oldBitmap=SelectObject(memoryDC,bitmap);
   if(!oldBitmap||oldBitmap==HGDI_ERROR)return false;
 }
 width=w;height=h;return true;
}
void render(){
 const float clear[4]={0,0,0,0};
 context->OMSetRenderTargets(1,&target,nullptr);
 context->ClearRenderTargetView(target,clear);
 ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
 context->OMSetRenderTargets(0,nullptr,nullptr);
 if(!gpuComposition)context->CopyResource(readback,surface);
}
bool present(HWND hwnd){
 D3D11_MAPPED_SUBRESOURCE mapped{};
 if(FAILED(context->Map(readback,0,D3D11_MAP_READ,0,&mapped)))return false;
 for(UINT y=0;y<height;++y)std::memcpy(static_cast<unsigned char*>(pixels)+size_t(y)*width*4,static_cast<const unsigned char*>(mapped.pData)+size_t(y)*mapped.RowPitch,size_t(width)*4);
 context->Unmap(readback,0);
 RECT rect{};GetWindowRect(hwnd,&rect);
 POINT dst{rect.left,rect.top},src{0,0};SIZE size{static_cast<LONG>(width),static_cast<LONG>(height)};
 BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 return UpdateLayeredWindow(hwnd,nullptr,&dst,&size,memoryDC,&src,0,&blend,ULW_ALPHA)!=FALSE;
}
int renderTest(){
 if(!initDevice(true)||!createSurface(900,700,false)){cleanup();return 10;}
 IMGUI_CHECKVERSION();ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize=ImVec2(900,700);blossom::LoadFonts();
 if(!ImGui_ImplDX11_Init(device,context)){ImGui::DestroyContext();cleanup();return 11;}
 bool pass=false;
 {
   blossom::Interface ui;
   for(int i=0;i<90;++i){io.DeltaTime=1.f/60;ImGui_ImplDX11_NewFrame();ImGui::NewFrame();ui.Draw();ImGui::Render();}
   render();D3D11_MAPPED_SUBRESOURCE mapped{};
   if(SUCCEEDED(context->Map(readback,0,D3D11_MAP_READ,0,&mapped))){
     auto at=[&](UINT x,UINT y){return static_cast<const unsigned char*>(mapped.pData)+size_t(y)*mapped.RowPitch+x*4;};
     auto transparent=[&](UINT x,UINT y){auto* p=at(x,y);return p[0]==0&&p[1]==0&&p[2]==0&&p[3]==0;};
     pass=transparent(0,0)&&transparent(899,0)&&transparent(0,699)&&transparent(899,699)&&at(450,350)[3]>240;
     // A layered window expects premultiplied pixels: each RGB channel <= A.
     for(UINT y=0;y<height&&pass;++y)for(UINT x=0;x<width;++x){auto* p=at(x,y);if(p[0]>p[3]||p[1]>p[3]||p[2]>p[3]){pass=false;break;}}
     context->Unmap(readback,0);
   }
 }
 ImGui_ImplDX11_Shutdown();ImGui::DestroyContext();cleanup();return pass?0:12;
}
RECT workArea(){
 RECT area{};
 if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0))area={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
 return area;
}
}
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
static LRESULT WINAPI WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
 if(ImGui::GetCurrentContext()&&ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))return TRUE;
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_SIZE:if(wp!=SIZE_MINIMIZED){nextW=LOWORD(lp);nextH=HIWORD(lp);}return 0;
 case WM_DISPLAYCHANGE:{auto a=workArea();SetWindowPos(hwnd,nullptr,a.left,a.top,a.right-a.left,a.bottom-a.top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
 case WM_SYSCOMMAND:if((wp&0xfff0)==SC_KEYMENU)return 0;break;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR command,int){
 if(command&&std::wcsstr(command,L"--render-test"))return renderTest();
 ImGui_ImplWin32_EnableDpiAwareness();
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"BlossomNativeUI";wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
 if(!RegisterClassExW(&wc))return 1;
 RECT a=workArea();
 HWND hwnd=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_APPWINDOW,wc.lpszClassName,L"Blossom",WS_POPUP|WS_MINIMIZEBOX,a.left,a.top,a.right-a.left,a.bottom-a.top,nullptr,nullptr,instance,nullptr);
 bool initialized=hwnd&&initDevice();
 if(initialized&&!createComposition(hwnd,a.right-a.left,a.bottom-a.top)){
   // Recreate with layered styles for systems without GPU composition support.
   DestroyWindow(hwnd);MSG stale{};while(PeekMessageW(&stale,nullptr,WM_QUIT,WM_QUIT,PM_REMOVE)){}
   hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_APPWINDOW,wc.lpszClassName,L"Blossom (compatibility mode)",WS_POPUP|WS_MINIMIZEBOX,a.left,a.top,a.right-a.left,a.bottom-a.top,nullptr,nullptr,instance,nullptr);
   initialized=hwnd&&createSurface(a.right-a.left,a.bottom-a.top);
 }
 if(!initialized){
   cleanup();if(hwnd)DestroyWindow(hwnd);UnregisterClassW(wc.lpszClassName,instance);
   MessageBoxW(nullptr,L"Could not initialize the DirectX 11 transparent UI.",L"Blossom",MB_ICONERROR);return 2;
 }
 IMGUI_CHECKVERSION();ImGui::CreateContext();ImGui::GetIO().IniFilename=nullptr;blossom::LoadFonts();
 bool win=ImGui_ImplWin32_Init(hwnd),dx=win&&ImGui_ImplDX11_Init(device,context);
 if(!dx){if(win)ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();cleanup();DestroyWindow(hwnd);UnregisterClassW(wc.lpszClassName,instance);return 3;}
 ShowWindow(hwnd,SW_SHOWNORMAL);
 bool done=false;int result=0;
 {
   blossom::Interface ui;
   using Clock=std::chrono::steady_clock;
   while(!done){
     auto start=Clock::now();MSG msg;
     while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);if(msg.message==WM_QUIT)done=true;}
     if(done)break;if(IsIconic(hwnd)){Sleep(50);continue;}
     if(nextW&&nextH){UINT w=nextW,h=nextH;nextW=nextH=0;if((w!=width||h!=height)&&!(gpuComposition?resizeComposition(w,h):createSurface(w,h))){result=4;break;}}
     ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();ui.Draw();ImGui::Render();render();
     if(gpuComposition){
       if(!updateRegions(hwnd,ui.Regions())){result=6;break;}
       HRESULT status=swapChain->Present(1,0);
       if(FAILED(status)){result=5;break;}
       if(status==DXGI_STATUS_OCCLUDED)Sleep(16);
     }else{
       if(!present(hwnd)){result=5;break;}
       std::this_thread::sleep_until(start+std::chrono::milliseconds(16));
     }
   }
 }
 ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();cleanup();DestroyWindow(hwnd);UnregisterClassW(wc.lpszClassName,instance);
 if(result)MessageBoxW(nullptr,L"Transparent UI rendering failed.",L"Blossom",MB_ICONERROR);
 return result;
}
