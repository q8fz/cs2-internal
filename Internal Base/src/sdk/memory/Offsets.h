#pragma once
#include <cstdint>
#include <cstddef>

namespace Offsets
{
    // -> Engine / Client Globals
    constexpr uintptr_t dwEntityList = 0x24AF268;
    constexpr uintptr_t dwLocalPlayerPawn = 0x2069B50;
    constexpr uintptr_t dwLocalPlayerController = 0x22F4188;
    constexpr uintptr_t dwViewMatrix = 0x230FF20;
    constexpr uintptr_t dwViewRender = 0x2310338;
    constexpr uintptr_t dwViewAngles = 0x231A648;
    constexpr uintptr_t dwGlobalVars = 0x205E5C0;
    constexpr uintptr_t m_flCurTime = 0x2C;
    constexpr uintptr_t m_iFrameCount = 0x20;

	// -> client.dll.hpp -> C_BaseEntity 
    constexpr uintptr_t m_iHealth = 0x354;
    constexpr uintptr_t m_iTeamNum = 0x3F3;
    constexpr uintptr_t m_lifeState = 0x35C;
    constexpr uintptr_t m_vOldOrigin = 0x1588;
    constexpr uintptr_t m_pGameSceneNode = 0x338;
    constexpr uintptr_t m_pCollision = 0x348;
    constexpr uintptr_t m_entitySpottedState = 0x26E0;
    constexpr uintptr_t m_bSpotted = 0x8;
    constexpr uintptr_t m_bSpottedByMask = 0xC;

    // -> client.dll.hpp -> CGameSceneNode
    constexpr uintptr_t m_vecAbsOrigin = 0xD0;
    constexpr uintptr_t m_modelState = 0x160;

    // -> client.dll.hpp -> CCollisionProperty
    constexpr uintptr_t m_vecMins = 0x40;
    constexpr uintptr_t m_vecMaxs = 0x4C;

    // -> client.dll.hpp -> C_BasePlayerPawn
    constexpr uintptr_t m_pCameraServices = 0x1410; 
    constexpr uintptr_t m_pWeaponServices = 0x13D8; 
    constexpr uintptr_t m_vecViewOffset = 0xD58;
    constexpr uintptr_t m_aimPunchAngle = 0x16CC;
    constexpr uintptr_t m_aimPunchAngleVel = 0x16D8;
    constexpr uintptr_t m_iShotsFired = 0x270C;
    constexpr uintptr_t m_fFlags = 0x400;
    constexpr uintptr_t m_flFOVSensitivityAdjust = 0x1580;
    constexpr uintptr_t m_flFOV = 0x62C;
    constexpr uintptr_t m_bVerticalFOV = 0x611;
    constexpr uintptr_t m_flViewmodelFOV = 0x2424;
    constexpr uintptr_t m_bResumeZoom = 0x26F9;
    constexpr uintptr_t m_bIsScoped = 0x26F8;
    constexpr uintptr_t m_iIDEntIndex = 0x3EAC;
    constexpr uintptr_t m_bIsBuyMenuOpen = 0x171A;
    constexpr uintptr_t m_hActiveWeapon = 0x60; // Pawn -> WeaponServices -> m_hActiveWeapon
    constexpr uintptr_t m_zoomLevel = 0x1F40; // Weapon -> m_zoomLevel

    // -> client.dll.hpp -> CCSPlayerBase_CameraServices
    constexpr uintptr_t m_iFOV = 0x290;
    constexpr uintptr_t m_iFOVStart = 0x294;
    constexpr uintptr_t m_flFOVTime = 0x298;
    constexpr uintptr_t m_flFOVRate = 0x29C;
    constexpr uintptr_t m_hZoomOwner = 0x2A0;
    constexpr uintptr_t m_flLastShotFOV = 0x2A4;

    // -> client.dll.hpp -> CCSPlayerController
    constexpr uintptr_t m_iDesiredFOV = 0x78C;
    constexpr uintptr_t m_iszPlayerName = 0x860;
    constexpr uintptr_t m_hPlayerPawn = 0x90C;
    constexpr uintptr_t m_bPawnIsAlive = 0x914;

    // -> C_CSWeaponBase
    constexpr uintptr_t m_VData = 0x388; 
    constexpr uintptr_t m_flZoomTime0 = 0x720;
    constexpr uintptr_t m_flZoomTime1 = 0x724;
    constexpr uintptr_t m_flZoomTime2 = 0x728;

    // -> C_PlantedC4
    constexpr uintptr_t m_bBombTicking = 0x1170;
    constexpr uintptr_t m_flC4Blow = 0x11A0;
    constexpr uintptr_t m_nBombSite = 0x1174;

    // -> Glow
    constexpr uintptr_t dwGlowManager = 0x230ACE8;
    constexpr uintptr_t m_Glow = 0xCC0; 
    constexpr uintptr_t m_glowColorOverride = 0x40; 
    constexpr uintptr_t m_iGlowType = 0x30;
    constexpr uintptr_t m_bGlowing = 0x51;
    constexpr uintptr_t m_unWeaponHash = 0x16C4;
}
