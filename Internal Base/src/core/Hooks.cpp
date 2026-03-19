#include "Hooks.h"
#include <Windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_impl_win32.h"
#include "../../ext/imgui/imgui_impl_dx11.h"
#include "../../ext/minhook/MinHook.h"

#include "../../src/menu/Menu.h"
#include "../../src/feature/visuals/Visuals.h"
#include "../../src/sdk/entity/EntityManager.h"
#include "../sdk/utils/Globals.h"
#include "../sdk/utils/Utils.h"
#include "../sdk/memory/Offsets.h"
#include "../sdk/memory/PatternScan.h"
#include "../sdk/utils/CCSGOInput.h"
#include "../sdk/classes/CViewSetup.h"
#include "../sdk/entity/Classes.h"
#include "../sdk/classes/SceneSystem.h"
#include "../sdk/interfaces/Interfaces.h"
#include "../feature/misc/Misc.h"
#include "../feature/combat/legitbot/Aimbot.h"
#include <cmath>
#include <thread>
#include <atomic>

#pragma comment(lib, "d3d11.lib")

static ID3D11Device* g_Device = nullptr;
static ID3D11DeviceContext* g_Context = nullptr;
static ID3D11RenderTargetView* g_RTV = nullptr;
static HWND                     g_Window = nullptr;
static bool                     g_Init = false;
static IDXGISwapChain*         g_CurrentSwapChain = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND, UINT, WPARAM, LPARAM
);

static std::thread g_FOVThread;
static std::atomic<bool> g_UnloadHooks{ false };

namespace Hooks {

// Frame-Global Cache for stability
inline uintptr_t g_CachedPawn = 0;
inline uintptr_t g_CachedController = 0;

static bool IsPawnValid(C_CSPlayerPawn* pawn)
{
    uintptr_t pPawn = reinterpret_cast<uintptr_t>(pawn);
    // Strict range check for user-mode addresses in 64-bit Windows
    if (!pawn || !Utils::IsValidPtr(pPawn) || pPawn < 0x1000000 || pPawn > 0x00007FFFFFFFFFFF) 
        return false;

    __try {
        int health = Utils::SafeRead<int>(pPawn + Offsets::m_iHealth);
        if (health <= 0 || health > 100) return false;

        uint8_t lifeState = Utils::SafeRead<uint8_t>(pPawn + Offsets::m_lifeState);
        if (lifeState != 0) return false;

        uint32_t team = Utils::SafeRead<uint32_t>(pPawn + Offsets::m_iTeamNum);
        if (team < 2 || team > 3) return false;

        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static void UpdateFOV(C_CSPlayerPawn* localPawn, C_CSPlayerController* localController)
{
    if (!IsPawnValid(localPawn)) return;

    __try {
        uintptr_t pPawn = reinterpret_cast<uintptr_t>(localPawn);
        uintptr_t pCtrl = reinterpret_cast<uintptr_t>(localController);
        
        // Final sanity check for pointer ranges
        if (pPawn < 0x1000000 || pPawn > 0x00007FFFFFFFFFFF || pCtrl < 0x1000000 || pCtrl > 0x00007FFFFFFFFFFF) 
            return;

        // Safety: Do not override FOV while scoped or in Buy Menu
        if (Utils::SafeRead<bool>(pPawn + Offsets::m_bIsScoped) || Utils::SafeRead<bool>(pPawn + Offsets::m_bIsBuyMenuOpen))
            return;

        float targetFov = static_cast<float>(static_cast<int>(Globals::visuals_fov));
        if (targetFov < 1.0f || targetFov > 170.0f) targetFov = 90.0f;

        // 1. Controller Write (DesiredFOV)
        if (Utils::IsValidPtr(pCtrl))
        {
            uint32_t currentDesired = Utils::SafeRead<uint32_t>(pCtrl + Offsets::m_iDesiredFOV);
            if (currentDesired > 0 && currentDesired < 180 && currentDesired != static_cast<uint32_t>(targetFov))
                Utils::SafeWrite<uint32_t>(pCtrl + Offsets::m_iDesiredFOV, static_cast<uint32_t>(targetFov));
        }

        // 2. Pawn CameraServices Write (Stable Write)
        uintptr_t cameraServices = Utils::SafeRead<uintptr_t>(pPawn + Offsets::m_pCameraServices);
        if (Utils::IsValidPtr(cameraServices) && cameraServices > 0x1000000 && cameraServices < 0x00007FFFFFFFFFFF)
        {
            // Set Current and Start FOV to target
            Utils::SafeWrite<uint32_t>(cameraServices + Offsets::m_iFOV, static_cast<uint32_t>(targetFov));
            Utils::SafeWrite<uint32_t>(cameraServices + Offsets::m_iFOVStart, static_cast<uint32_t>(targetFov));
        }

        // 3. Viewmodel FOV
        float currentVmFov = Utils::SafeRead<float>(pPawn + Offsets::m_flViewmodelFOV);
        if (currentVmFov > 0.0f && currentVmFov < 180.0f && currentVmFov != targetFov)
            Utils::SafeWrite<float>(pPawn + Offsets::m_flViewmodelFOV, targetFov);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

void FOVPhantomThread()
{
    while (!g_UnloadHooks) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

        if (!Globals::visuals_fov_enabled || !g_CachedPawn)
            continue;

        __try {
            auto localPawn = reinterpret_cast<C_CSPlayerPawn*>(g_CachedPawn);
            auto localCtrl = reinterpret_cast<C_CSPlayerController*>(g_CachedController);

            // Re-validate pointers before use from background thread
            if (g_CachedPawn >= 0x1000000 && g_CachedPawn < 0x00007FFFFFFFFFFF)
                UpdateFOV(localPawn, localCtrl);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}

static bool hkWndProcInternal(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (Menu::IsOpen)
    {
        ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
        
        switch (msg)
        {
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
        case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
        case WM_KEYDOWN: case WM_KEYUP: case WM_SYSKEYDOWN: case WM_SYSKEYUP:
        case WM_CHAR:
            return true;
        }
    }
    return false;
}

LRESULT __stdcall hkWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (hkWndProcInternal(hWnd, msg, wParam, lParam))
        return true;

    if (!oWndProc)
        return CallWindowProcW(DefWindowProcW, hWnd, msg, wParam, lParam);

    return CallWindowProc(oWndProc, hWnd, msg, wParam, lParam);
}

void PresentInternal(IDXGISwapChain* swapChain, UINT sync, UINT flags)
{
    __try {
        if (!g_Init || g_CurrentSwapChain != swapChain)
        {
            if (g_Init)
            {
                ImGui_ImplDX11_Shutdown();
                ImGui_ImplWin32_Shutdown();
                if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
                if (g_RTV) { g_RTV->Release(); g_RTV = nullptr; }
                if (g_Context) { g_Context->Release(); g_Context = nullptr; }
                if (g_Device) { g_Device->Release(); g_Device = nullptr; }
                g_Init = false;
            }

            if (FAILED(swapChain->GetDevice(__uuidof(ID3D11Device), (void**)&g_Device)))
                return;

            g_Device->GetImmediateContext(&g_Context);
            DXGI_SWAP_CHAIN_DESC sd{};
            swapChain->GetDesc(&sd);
            g_Window = sd.OutputWindow;
            ID3D11Texture2D* backBuffer = nullptr;
            if (SUCCEEDED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer)))
            {
                g_Device->CreateRenderTargetView(backBuffer, nullptr, &g_RTV);
                backBuffer->Release();
            }

            if (!oWndProc) {
                oWndProc = (WNDPROC)SetWindowLongPtr(g_Window, GWLP_WNDPROC, (LONG_PTR)hkWndProc);
            }

            ImGui::CreateContext();
            ImGui_ImplWin32_Init(g_Window);
            ImGui_ImplDX11_Init(g_Device, g_Context);
            
            Menu::Initialize(g_Device);
            g_CurrentSwapChain = swapChain;
            g_Init = true;
        }

        Globals::ScreenWidth = (int)ImGui::GetIO().DisplaySize.x;
        Globals::ScreenHeight = (int)ImGui::GetIO().DisplaySize.y;

        if (!g_RTV || !g_Context || !g_Init) return;

        uintptr_t client = Memory::GetModuleBase("client.dll");
        if (client)
        {
            for (int i = 0; i < 16; i++) {
                Globals::ViewMatrix[i] = Utils::SafeRead<float>(client + Offsets::dwViewMatrix + (i * sizeof(float)));
            }

            uintptr_t localPawnAddr = Utils::SafeRead<uintptr_t>(client + Offsets::dwLocalPlayerPawn);
            uintptr_t localCtrlAddr = Utils::SafeRead<uintptr_t>(client + Offsets::dwLocalPlayerController);

            auto localPawn = reinterpret_cast<C_CSPlayerPawn*>(localPawnAddr);
            auto localCtrl = reinterpret_cast<C_CSPlayerController*>(localCtrlAddr);

            if (IsPawnValid(localPawn))
            {
                // Update Cache for high-frequency thread
                g_CachedPawn = localPawnAddr;
                g_CachedController = localCtrlAddr;
            }
            else
            {
                // Invalidate Cache if pawn is not ready/alive
                g_CachedPawn = 0;
                g_CachedController = 0;
            }
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (GetAsyncKeyState(Globals::menu_key) & 1)
            Menu::IsOpen = !Menu::IsOpen;

        Menu::Render();
        Visuals::Render();
        Misc::Render();

        ImGui::Render();
        g_Context->OMSetRenderTargets(1, &g_RTV, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags)
{
    if (!oPresent) return pSwapChain->Present(SyncInterval, Flags);
    PresentInternal(pSwapChain, SyncInterval, Flags);
    return oPresent(pSwapChain, SyncInterval, Flags);
}

bool __fastcall hkCreateMove(void* pInput, int nSlot, uint8_t a3)
{
    if (!oCreateMove) return false;
    bool result = oCreateMove(pInput, nSlot, a3);

    
    return result;
}

void __fastcall hkDrawAggregateSceneObject(void* a1, void* a2, c_aggregate_object_array* a3)
{
    if (!oDrawAggregateSceneObject) return;
    oDrawAggregateSceneObject(a1, a2, a3);

    // FOV updates moved to dedicated Phantom Thread for total stability and persistence.
}

void __fastcall hkGeneratePrimitives(void* __this, void* object, void* a3, c_mesh_primitive_output_buffer* render_buf)
{
    if (!oGeneratePrimitives) return;
    oGeneratePrimitives(__this, object, a3, render_buf);

    // FOV updates permanently removed from this hook to prevent buy-menu crashes.
}

void Setup()
{
    if (MH_Initialize() != MH_OK)
        return;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"DummyDX";

    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* sc = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    D3D_FEATURE_LEVEL fl;

    if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, &ctx)))
    {
        void** vtable = *reinterpret_cast<void***>(sc);
        MH_CreateHook(vtable[8], &hkPresent, reinterpret_cast<void**>(&oPresent));
        MH_EnableHook(vtable[8]);
        sc->Release();
        dev->Release();
        ctx->Release();
    }

    Interfaces::Setup();

    uintptr_t drawAggregateAddr = Memory::PatternScan("scenesystem.dll", "48 89 54 24 ?? 55 57 48 8D AC 24 ?? ?? ?? ?? B8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 2B E0 4D 8B D0");
    if (drawAggregateAddr)
    {
        MH_CreateHook((void*)drawAggregateAddr, &hkDrawAggregateSceneObject, reinterpret_cast<void**>(&oDrawAggregateSceneObject));
        MH_EnableHook((void*)drawAggregateAddr);
    }

    uintptr_t generatePrimitivesAddr = Memory::PatternScan("client.dll", "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 30 48 8B 01 48 8B F1");
    if (generatePrimitivesAddr)
    {
        MH_CreateHook((void*)generatePrimitivesAddr, &hkGeneratePrimitives, reinterpret_cast<void**>(&oGeneratePrimitives));
        MH_EnableHook((void*)generatePrimitivesAddr);
    }

    MH_EnableHook(MH_ALL_HOOKS);

    g_UnloadHooks = false;
    g_FOVThread = std::thread(FOVPhantomThread);

    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

void Destroy()
{
    g_UnloadHooks = true;
    if (g_FOVThread.joinable())
        g_FOVThread.join();

    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();

    if (g_Window && oWndProc)
        SetWindowLongPtr(g_Window, GWLP_WNDPROC, (LONG_PTR)oWndProc);

    if (!g_Init) return;

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    if (g_RTV)     g_RTV->Release();
    if (g_Context) g_Context->Release();
    if (g_Device)  g_Device->Release();

    g_Init = false;
}

} // namespace Hooks
