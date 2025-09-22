// img.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
#include <cstdint> 
#include <iostream>
#include "Render/imgui/imgui.h"
#include "Render/imgui/imgui_impl_win32.h"
#include "Render/imgui/imgui_impl_dx11.h"
#include "Render/imgui/KeyBind.h"
#include "W2S.h"
#include "memory.h"
#include "RobloxItem.h"
#include "rbx.h"
#include "structures.h"
#include "options.h"
#include "esp.h"
#include "load.h"

// Hack
#include "aimbot.h"

#include <thread>
#include <d3d11.h>
#include <tchar.h>
#include <Windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "winhttp.lib")


// Forward declare message handler
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// Globals
static bool                     g_SwapChainOccluded = false;
HWND                    g_hWnd = nullptr;
ID3D11Device* g_pd3dDevice = nullptr;
ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
IDXGISwapChain* g_pSwapChain = nullptr;
ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;


ImVec2 g_fovCirclePos(0, 0);

bool IsGameOnTop(const std::string& expectedTitle) {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;

    char windowTitle[256];
    int length = GetWindowTextA(hwnd, windowTitle, sizeof(windowTitle));

    if (length == 0) return false;

    return expectedTitle == std::string(windowTitle);
}

void FOVUpdateThread() {
    while (true) {
        if (!Options::Aimbot::ShowFOV) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
		}
        POINT p;
        GetCursorPos(&p);
        g_fovCirclePos = ImVec2((float)p.x, (float)p.y); // update position
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
// Helpers

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}


void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}
bool CreateDeviceD3D(HWND hWnd)
{
    // Setup swap chain
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 4;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;

    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

void SetTransparency(HWND hwnd, bool boolean)
{
    LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
    if (boolean)
    {
        exStyle |= WS_EX_TRANSPARENT;
        SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
    }
    else
    {
        exStyle &= ~WS_EX_TRANSPARENT;
        SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
    }
}
RobloxItem* g_selectedNode = nullptr; // Node được chọn hiện tại
void DrNode(const RobloxItem& node) {
    const auto& children = node.GetChildren();

    
        ImGuiTreeNodeFlags flags = (g_selectedNode == &node ? ImGuiTreeNodeFlags_Selected : 0);
        if (ImGui::TreeNodeEx(node.Name().c_str(), flags)) {
            if (ImGui::IsItemClicked()) {
                g_selectedNode = const_cast<RobloxItem*>(&node);
            }

            for (auto& child : children) {
                DrNode(child);
            }
            ImGui::TreePop();
        }

}

// Main code
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
    static bool showMenu = true;
    AllocConsole();

    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout); // redirect stdout
    freopen_s(&fp, "CONIN$", "r", stdin);   // redirect stdin

    std::cout << "Hello from std::cout!\n";

    // Register window class
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L,
        GetModuleHandle(NULL), NULL, NULL, NULL, NULL,
        _T("ImGui Example"), NULL };


    RegisterClassEx(&wc);
    g_hWnd = ::CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED ,
        wc.lpszClassName,
        L"redstoneprojrjr&kam546",
        WS_POPUP,
        0, 0, 1920 + 1, 1080 + 1,
        nullptr, nullptr, wc.hInstance, nullptr);

    SetLayeredWindowAttributes(g_hWnd, RGB(0, 0, 0), 255, LWA_ALPHA);
    MARGINS Margin = { -1 };
    DwmExtendFrameIntoClientArea(g_hWnd, &Margin);

    if (!CreateDeviceD3D(g_hWnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    }


    ShowWindow(g_hWnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hWnd);

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hWnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);



    std::thread(load::LoadOffsets).detach();
    std::thread(aimbot::StartAim).detach();
	std::thread(FOVUpdateThread).detach();
    std::thread(aimbot::HackSpeed).detach();


  
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    bool done = false;
    while (!done)
    {
		

        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        if (g_SwapChainOccluded && g_pSwapChain->Present(0, 0) == DXGI_STATUS_OCCLUDED)
        {
            ::Sleep(10);
            continue;
        }
        g_SwapChainOccluded = false;

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImVec2 screenCenter(1920 / 2.0f, 1080 / 2.0f);
        ImVec2 windowSize(300, 200);

        static bool firstTime = true;
        if (firstTime) {
            ImGui::SetNextWindowPos(
                ImVec2(screenCenter.x - windowSize.x / 2, screenCenter.y - windowSize.y / 2),
                ImGuiCond_Once
            );
            firstTime = false;
        }

        if (GetAsyncKeyState(VK_INSERT) & 1) // change this if u don't have an insert key
        {
            SetTransparency(g_hWnd, showMenu);
            showMenu = !showMenu;
        }

        if (IsGameOnTop("Roblox"))
        {
            esp::esp3d(ImGui::GetBackgroundDrawList());
        }


        // Vẽ FOV
        if (Options::Aimbot::ShowFOV)
            ImGui::GetBackgroundDrawList()->AddCircle(g_fovCirclePos, Options::Aimbot::Range, IM_COL32(255, 0, 0, 255), 0, 2);

        if (showMenu)
        {
            ImGui::Begin("Aimbot GUI");
            if (ImGui::BeginTabBar("##MainTabs"))
            {
                // Tab 1: Aimbot
                if (ImGui::BeginTabItem("Aimbot"))
                {
                    ImGui::Checkbox("Enable Aimbot", &Options::Aimbot::Aimbot);
                    ImGui::Checkbox("Show FOV", &Options::Aimbot::ShowFOV);
                    ImGui::SliderFloat("Aimbot FOV", &Options::Aimbot::Range, 10.0f, 540.0f);
                    ImGui::SliderFloat("Check Delay", &Options::Aimbot::CheckDelay, 0.0f, 100.0f);
                    ImGui::EndTabItem();
                }

                // Tab 2: Misc
                if (ImGui::BeginTabItem("Misc"))
                {
                    ImGui::Checkbox("Enable Speed", &Options::Misc::SpeedEnabled);
                    ImGui::SliderFloat("Speed", &Options::Misc::Walkspeed, 10.0f, 999.0f);
                    ImGui::EndTabItem();
                }

                // Tab 3: ESP
                if (ImGui::BeginTabItem("ESP"))
                {
                    ImGui::Checkbox("Esp Headers", &Options::ESP::EspHead);
                    ImGui::Checkbox("Esp Trace", &Options::ESP::EspTrace);
                    ImGui::Checkbox("Esp Name", &Options::ESP::EspName);
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("AA"))
                {
                    ImGui::Columns(2, nullptr, true);

                    // Column 1: Explorer
                    RobloxItem dm = rbx::getDataModel();
                    for (auto& service : dm.GetChildren())
                        DrNode(service);

                    // Column 2: Properties
                    ImGui::NextColumn();
                    ImGui::BeginChild("Properties", ImVec2(0, 0), true); // width=0 để fill column
                    if (g_selectedNode) {
                        ImGui::Text("Name: %s", g_selectedNode->Name().c_str());
                        ImGui::Text("Class: %s", g_selectedNode->Class().c_str());
                    }
                    ImGui::EndChild(); // <- phải ở đây

                    ImGui::Columns(1); // reset column

                    ImGui::EndTabItem();
                }

                ImGui::EndTabBar();
            }
            ImGui::End();

            // Render
            
        }
        

            

        ImGui::Render();
        const float clear_color[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        HRESULT hr = g_pSwapChain->Present(0, 0);
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }


    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    DestroyWindow(g_hWnd);
    UnregisterClass(wc.lpszClassName, wc.hInstance);

    return 0;
}

// Windows message handler
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {

    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
