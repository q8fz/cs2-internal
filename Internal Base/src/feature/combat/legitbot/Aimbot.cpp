#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "Aimbot.h"
#include "../../../sdk/utils/Globals.h"
#include "../../../sdk/memory/Offsets.h"
#include "../../../sdk/memory/PatternScan.h"
#include "../../../sdk/utils/Utils.h"
#include "../../../sdk/entity/EntityManager.h"
#include "../../../sdk/utils/CCSGOInput.h"
#include "../../../sdk/interfaces/Interfaces.h"
#include "../../../sdk/classes/SceneSystem.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

namespace Aimbot {

static bool IsVisible(C_CSPlayerPawn* target)
{
    if (!Globals::aim_vis_check)
        return true;

    auto localController = EntityManager::Get().GetLocalController();
    if (!localController) return true;

    // Stable bitwise check against the local player index
    int localIndex = Utils::SafeRead<int>(reinterpret_cast<uintptr_t>(localController) + 0x10); // m_index

    uintptr_t spottedState = reinterpret_cast<uintptr_t>(target) + Offsets::m_entitySpottedState;
    uint32_t spottedByMask = Utils::SafeRead<uint32_t>(spottedState + 0xC); // m_bSpottedByMask

    if (localIndex >= 0 && localIndex < 32)
    {
        return (spottedByMask & (1 << localIndex)) != 0;
    }

    return Utils::SafeRead<bool>(spottedState + 0x8, false); // Fallback: m_bSpotted
}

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

static void RunInternal()
{
    static int lastTargetIndex = -1;

    if (!Globals::aim_enabled || !(GetAsyncKeyState(Globals::aim_key) & 0x8000))
    {
        lastTargetIndex = -1;
        return;
    }

    uintptr_t client = Memory::GetModuleBase("client.dll");
    if (!client) return;

    auto localPawn = EntityManager::Get().GetLocalPawn();
    if (!localPawn || !Utils::SafeAlive(localPawn))
    {
        lastTargetIndex = -1;
        return;
    }

    uintptr_t scene = Utils::SafeRead<uintptr_t>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_pGameSceneNode);
    if (!Utils::IsValidPtr(scene)) return;

    Vector localOrigin = Utils::SafeRead<Vector>(scene + Offsets::m_vecAbsOrigin);
    Vector viewOffset = Utils::SafeRead<Vector>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_vecViewOffset);
    Vector localPos = localOrigin + viewOffset;
    
    uintptr_t viewAnglesAddr = client + Offsets::dwViewAngles;
    if (!Utils::IsValidPtr(viewAnglesAddr)) return;

    Vector currentAngles = Utils::SafeRead<Vector>(viewAnglesAddr);

    const Entity_t* bestTarget = nullptr;
    Vector bestTargetPos;

    auto entities = EntityManager::Get().GetEntities();

    float currentFov = Globals::visuals_fov_enabled ? Globals::visuals_fov : 90.0f;
    float fovScale = currentFov / 90.0f;
    float scaledAimFov = Globals::aim_fov * fovScale;

    // Aimlock logic
    if (Globals::aim_persistent && lastTargetIndex != -1)
    {
        for (const auto& entity : entities)
        {
            if (entity.index == lastTargetIndex && entity.pawn && Utils::SafeAlive(entity.pawn) && entity.isEnemy)
            {
                BoneID bones[] = { BoneID::Head, BoneID::Neck, BoneID::Spine, BoneID::Pelvis };
                BoneID targetBone = bones[std::clamp(Globals::aim_hitbox, 0, 3)];
                Vector bonePos = Utils::GetBonePos(entity.pawn, targetBone);
                
                if (!bonePos.IsZero() && IsVisible(entity.pawn))
                {
                    Vector angle = CalculateAngle(localPos, bonePos);
                    float fov = GetFov(currentAngles, angle);

                    if (fov < scaledAimFov * 2.0f) 
                    {
                        bestTarget = &entity;
                        bestTargetPos = bonePos;
                        break;
                    }
                }
            }
        }
    }

    if (!bestTarget)
    {
        float bestFov = scaledAimFov;
        for (const auto& entity : entities)
        {
            if (!entity.pawn || !entity.isEnemy || !Utils::SafeAlive(entity.pawn)) continue;

            BoneID bones[] = { BoneID::Head, BoneID::Neck, BoneID::Spine, BoneID::Pelvis };
            BoneID targetBone = bones[std::clamp(Globals::aim_hitbox, 0, 3)];

            Vector bonePos = Utils::GetBonePos(entity.pawn, targetBone);
            if (bonePos.IsZero() || !IsVisible(entity.pawn)) continue;

            Vector angle = CalculateAngle(localPos, bonePos);
            float fov = GetFov(currentAngles, angle);

            if (fov < bestFov)
            {
                bestFov = fov;
                bestTarget = &entity;
                bestTargetPos = bonePos;
            }
        }
    }

    if (bestTarget)
    {
        lastTargetIndex = bestTarget->index;
        Vector angle = CalculateAngle(localPos, bestTargetPos);
        
        if (Globals::aim_smoothing > 1.0f)
        {
            Vector delta = angle - currentAngles;
            while (delta.y > 180) delta.y -= 360;
            while (delta.y < -180) delta.y += 360;
            angle = currentAngles + delta / Globals::aim_smoothing;
        }
        
        Utils::SafeWrite<Vector>(viewAnglesAddr, angle);
    }
    else
    {
        lastTargetIndex = -1;
    }
}

void Run()
{
    __try
    {
        RunInternal();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}

} // namespace Aimbot
