#include <d3d11.h>
#include <dxgi.h>
#include <cstdint>

class CViewSetup;
struct c_aggregate_object_array;
struct c_mesh_primitive_output_buffer;

namespace Hooks {
    void Setup();
    void Destroy();

    inline HRESULT(__stdcall* oPresent)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) = nullptr;
    HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
    void PresentInternal(IDXGISwapChain* swapChain, UINT sync, UINT flags);

    inline WNDPROC oWndProc = nullptr;
    LRESULT __stdcall hkWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    inline bool(__fastcall* oCreateMove)(void*, int, uint8_t) = nullptr;
    bool __fastcall hkCreateMove(void* pInput, int nSlot, uint8_t a3);

    inline void(__fastcall* oDrawAggregateSceneObject)(void*, void*, c_aggregate_object_array*) = nullptr;
    void __fastcall hkDrawAggregateSceneObject(void* a1, void* a2, c_aggregate_object_array* a3);

    inline void(__fastcall* oGeneratePrimitives)(void*, void*, void*, c_mesh_primitive_output_buffer*) = nullptr;
    void __fastcall hkGeneratePrimitives(void* __this, void* object, void* a3, c_mesh_primitive_output_buffer* render_buf);
}