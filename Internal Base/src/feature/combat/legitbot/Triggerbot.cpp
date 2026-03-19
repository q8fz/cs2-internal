#include "Triggerbot.h"
#include "../../../sdk/utils/Globals.h"
#include "../../../sdk/memory/Offsets.h"
#include "../../../sdk/utils/Utils.h"
#include "../../../sdk/memory/PatternScan.h"
#include "../../../sdk/entity/EntityManager.h"
#include <Windows.h>
#include <thread>
#include <chrono>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

namespace Triggerbot {

static Vector CalculateAngle(const Vector& source, const Vector& destination)
{
    Vector angle;
    Vector delta = destination - source;
    float hyp = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    angle.x = (float)(std::atan2(-delta.z, hyp) * (180.0f / M_PI));
    angle.y = (float)(std::atan2(delta.y, delta.x) * (180.0f / M_PI));
    angle.z = 0.0f;
    return angle;
}

static float GetFov(const Vector& viewAngle, const Vector& aimAngle)
{
    Vector delta = aimAngle - viewAngle;
    while (delta.y > 180) delta.y -= 360;
    while (delta.y < -180) delta.y += 360;
    return (float)std::sqrt(std::pow(delta.x, 2) + std::pow(delta.y, 2));
}

static bool IsVisible(C_CSPlayerPawn* target)
{
    auto localController = EntityManager::Get().GetLocalController();
    if (!localController) return true;

    int localIndex = Utils::SafeRead<int>(reinterpret_cast<uintptr_t>(localController) + 0x10); // m_index

    uintptr_t spottedState = reinterpret_cast<uintptr_t>(target) + Offsets::m_entitySpottedState;
    uint32_t spottedByMask = Utils::SafeRead<uint32_t>(spottedState + 0xC); // m_bSpottedByMask

    if (localIndex >= 0 && localIndex < 32)
    {
        return (spottedByMask & (1 << localIndex)) != 0;
    }

    return Utils::SafeRead<bool>(spottedState + 0x8, false); // Fallback: m_bSpotted
}

void Run()
{
    if (!Globals::trigger_enabled) return;
    if (!(GetAsyncKeyState(Globals::trigger_key) & 0x8000)) return;

    auto localPawn = EntityManager::Get().GetLocalPawn();
    if (!localPawn || !Utils::SafeAlive(localPawn)) return;

    bool shouldShoot = false;

    // Mode A: Crosshair ID (Precision)
    if (Globals::trigger_fov <= 0.01f)
    {
        int id = Utils::SafeRead<int>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_iIDEntIndex);
        if (id > 0)
        {
            auto entities = EntityManager::Get().GetEntities();
            for (const auto& entity : entities)
            {
                if (entity.index == id && entity.pawn && entity.isEnemy && Utils::SafeAlive(entity.pawn))
                {
                    shouldShoot = true;
                    break;
                }
            }
        }
    }
    // Mode B: FOV Loop (Auto-Shoot)
    else
    {
        uintptr_t client = Memory::GetModuleBase("client.dll");
        if (!client) return;

        uintptr_t viewAnglesAddr = client + Offsets::dwViewAngles;
        Vector currentAngles = Utils::SafeRead<Vector>(viewAnglesAddr);

        uintptr_t scene = Utils::SafeRead<uintptr_t>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_pGameSceneNode);
        Vector localOrigin = Utils::SafeRead<Vector>(scene + Offsets::m_vecAbsOrigin);
        Vector viewOffset = Utils::SafeRead<Vector>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_vecViewOffset);
        Vector localPos = localOrigin + viewOffset;

        auto entities = EntityManager::Get().GetEntities();
        for (const auto& entity : entities)
        {
            if (!entity.pawn || !entity.isEnemy || !Utils::SafeAlive(entity.pawn)) continue;

            // Check Visibility first
            if (!IsVisible(entity.pawn)) continue;

            // Check Head FOV
            Vector targetHead = Utils::GetBonePos(entity.pawn, BoneID::Head);
            if (!targetHead.IsZero())
            {
                Vector angle = CalculateAngle(localPos, targetHead);
                if (GetFov(currentAngles, angle) <= Globals::trigger_fov)
                {
                    shouldShoot = true;
                    break;
                }
            }

            // Check Chest FOV (Optional fallback for better consistency)
            Vector targetChest = Utils::GetBonePos(entity.pawn, BoneID::Spine);
            if (!targetChest.IsZero())
            {
                Vector angle = CalculateAngle(localPos, targetChest);
                if (GetFov(currentAngles, angle) <= Globals::trigger_fov)
                {
                    shouldShoot = true;
                    break;
                }
            }
        }
    }

    if (shouldShoot)
    {
        // Delay
        if (Globals::trigger_delay > 1.0f)
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(Globals::trigger_delay)));

        // Shoot
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(20)); // tiny hold to ensure registration
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);

        // Mini post-delay to prevent double-shotting single targets
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

}
