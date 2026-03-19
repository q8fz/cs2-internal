#include "RCS.h"
#include "../../../sdk/utils/Globals.h"
#include "../../../sdk/memory/Offsets.h"
#include "../../../sdk/utils/Utils.h"
#include "../../../sdk/memory/PatternScan.h"
#include "../../../sdk/entity/EntityManager.h"
#include <Windows.h>

namespace RCS {

static Vector lastPunch = { 0, 0, 0 };
static uint32_t lastWeaponHash = 0;

void Run()
{
    if (!Globals::rcs_enabled)
    {
        lastPunch = { 0, 0, 0 };
        return;
    }

    auto localPawn = EntityManager::Get().GetLocalPawn();
    if (!localPawn || !Utils::SafeAlive(localPawn))
    {
        lastPunch = { 0, 0, 0 };
        return;
    }

    // Smart Weapon Detection
    uint32_t currentWeaponHash = Utils::SafeRead<uint32_t>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_unWeaponHash);
    if (currentWeaponHash != lastWeaponHash)
    {
        lastPunch = { 0, 0, 0 };
        lastWeaponHash = currentWeaponHash;
    }

    // Always read current punch to maintain delta tracking even when not firing
    Vector punchAngle = Utils::SafeRead<Vector>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_aimPunchAngle);
    int shotsFired = Utils::SafeRead<int>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_iShotsFired);
    
    // We only apply mouse movement if we are actively firing
    if (shotsFired > 1 && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))
    {
        // Calculate the delta punch from the last frame
        Vector delta = punchAngle - lastPunch;

        // Filter: If delta.x is positive, the gun is recovering. We ignore to prevent "jump up".
        if (delta.x > 0.0f) delta.x = 0.0f;

        // Base Calibration: This is the user-adjustable sync factor
        float smartGain = 15.5f * Globals::rcs_calibration;

        // Account for Scope Sensitivity
        float sensitivityScale = Utils::SafeRead<float>(reinterpret_cast<uintptr_t>(localPawn) + Offsets::m_flFOVSensitivityAdjust, 1.0f);
        if (sensitivityScale <= 0.0f) sensitivityScale = 1.0f; 
        
        int moveX = (int)(delta.y * (2.0f * Globals::rcs_amount * smartGain * sensitivityScale));
        int moveY = (int)(-delta.x * (2.0f * Globals::rcs_amount * smartGain * sensitivityScale));

        if (moveX != 0 || moveY != 0)
        {
            mouse_event(MOUSEEVENTF_MOVE, moveX, moveY, 0, 0);
        }
    }
    
    lastPunch = punchAngle;
}

}
