#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include "blossom.hpp"
static ID3D11Device* device=nullptr;
static ID3D11DeviceContext* context=nullptr;
static IDXGISwapChain* chain=nullptr;
static ID3D11RenderTargetView* target=nullptr;
static UINT nextW=0,nextH=0;
static void dropTarget(){if(target){target->Release();target=nullptr;}}
static bool makeTarget(){ID3D11Texture2D* back=nullptr;if(FAILED(chain->GetBuffer(0,IID_PPV_ARGS(&back))))return false;HRESULT hr=device->CreateRenderTargetView(back,nullptr,&target);back->Release();return SUCCEEDED(hr);}
static void cleanup(){dropTarget();if(chain)chain->Release();if(context)context->Release();if(device)device->Release();chain=nullptr;context=nullptr;device=nullptr;}
static bool initD3D(HWND hwnd){DXGI_SWAP_CHAIN_DESC sd{};sd.BufferCount=2;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.OutputWindow=hwnd;sd.SampleDesc.Count=1;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;D3D_FEATURE_LEVEL got;const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0};HRESULT h=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,levels,2,D3D11_SDK_VERSION,&sd,&chain,&device,&got,&context);if(FAILED(h))h=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,levels,2,D3D11_SDK_VERSION,&sd,&chain,&device,&got,&context);return SUCCEEDED(h)&&makeTarget();}
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
static LRESULT WINAPI WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){if(ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))return TRUE;switch(msg){case WM_SIZE:if(wp!=SIZE_MINIMIZED){nextW=LOWORD(lp);nextH=HIWORD(lp);}return 0;case WM_SYSCOMMAND:if((wp&0xfff0)==SC_KEYMENU)return 0;break;case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(hwnd,msg,wp,lp);}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){ImGui_ImplWin32_EnableDpiAwareness();WNDCLASSEXW wc{sizeof(wc),CS_CLASSDC,WndProc,0,0,instance,nullptr,nullptr,nullptr,nullptr,L"BlossomPreview",nullptr};RegisterClassExW(&wc);HWND hwnd=CreateWindowW(wc.lpszClassName,L"Blossom — native UI preview",WS_OVERLAPPEDWINDOW,100,100,1100,800,nullptr,nullptr,instance,nullptr);if(!hwnd||!initD3D(hwnd)){cleanup();if(hwnd)DestroyWindow(hwnd);UnregisterClassW(wc.lpszClassName,instance);return 1;}ShowWindow(hwnd,SW_SHOWDEFAULT);UpdateWindow(hwnd);IMGUI_CHECKVERSION();ImGui::CreateContext();ImGui::GetIO().IniFilename=nullptr;blossom::LoadFonts();ImGui_ImplWin32_Init(hwnd);ImGui_ImplDX11_Init(device,context);{blossom::Interface ui;bool done=false;while(!done){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);if(msg.message==WM_QUIT)done=true;}if(done)break;if(IsIconic(hwnd)){Sleep(16);continue;}if(nextW&&nextH){dropTarget();if(FAILED(chain->ResizeBuffers(0,nextW,nextH,DXGI_FORMAT_UNKNOWN,0))||!makeTarget())break;nextW=nextH=0;}ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();ui.Draw();ImGui::Render();const float bg[4]={18/255.f,19/255.f,25/255.f,1};context->OMSetRenderTargets(1,&target,nullptr);context->ClearRenderTargetView(target,bg);ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());HRESULT h=chain->Present(1,0);if(h==DXGI_STATUS_OCCLUDED)Sleep(16);else if(FAILED(h))break;}}ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();cleanup();DestroyWindow(hwnd);UnregisterClassW(wc.lpszClassName,instance);return 0;}
