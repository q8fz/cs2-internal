#include <Windows.h>
#include <thread>
#include <chrono>
#include "Hooks.h"
#include "../../src/sdk/entity/EntityManager.h"
#include "../../src/feature/combat/legitbot/Aimbot.h"
#include "../../src/feature/combat/legitbot/Triggerbot.h"
#include "../../src/feature/combat/legitbot/RCS.h"

static HANDLE g_MainThread = nullptr;

DWORD WINAPI MainThread(LPVOID module)
{
    __try
    {
        Hooks::Setup();
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}

    while (!(GetAsyncKeyState(VK_END) & 1))
    {
        __try {
            EntityManager::Get().Update();
            Aimbot::Run();
            Triggerbot::Run();
            RCS::Run();
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    __try
    {
        Hooks::Destroy();
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}

    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        g_MainThread = CreateThread(
            nullptr,
            0,
            MainThread,
            hModule,
            0,
            nullptr
        );
    }

    return TRUE;
}
