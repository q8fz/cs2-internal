#include "EntityManager.h"
#include "../memory/PatternScan.h"
#include "../memory/Offsets.h"
#include "../utils/Utils.h"
#include <chrono>

// Helper for SEH without object unwinding issues
static bool SafeIsEnemy(uintptr_t pawnAddr, uintptr_t localAddr) {
    if (!pawnAddr || !localAddr) return false;
    int pawnTeam = Utils::SafeRead<int>(pawnAddr + Offsets::m_iTeamNum);
    int localTeam = Utils::SafeRead<int>(localAddr + Offsets::m_iTeamNum);
    return (localTeam != 0 && pawnTeam != localTeam);
}

static int SafeGetTeam(uintptr_t pawnAddr) {
    return Utils::SafeRead<int>(pawnAddr + Offsets::m_iTeamNum);
}

EntityManager::EntityManager()
{
    uintptr_t client = Memory::GetModuleBase("client.dll");
    entityListAddress = client ? client + Offsets::dwEntityList : 0;
    globalVarsAddress = client ? client + Offsets::dwGlobalVars : 0;
}

EntityManager& EntityManager::Get()
{
    static EntityManager instance;
    return instance;
}

void EntityManager::UpdateInternal()
{
    uintptr_t client = Memory::GetModuleBase("client.dll");
    if (!client) return;

    if (!entityListAddress) entityListAddress = client + Offsets::dwEntityList;
    if (!globalVarsAddress) globalVarsAddress = client + Offsets::dwGlobalVars;

    // Zero-Stun Protection: Skip update if memory is currently being re-allocated (Transition Lock)
    std::unique_lock lock(mutex, std::try_to_lock);
    if (!lock.owns_lock())
        return;

    uintptr_t listPtr = Utils::SafeRead<uintptr_t>(entityListAddress);
    if (!listPtr)
        return;

    // Snapshot local pointers using direct SafeRead (Prevents Accessor Crashes)
    uintptr_t localPawnAddr = Utils::SafeRead<uintptr_t>(client + Offsets::dwLocalPlayerPawn);
    uintptr_t localCtrlAddr = Utils::SafeRead<uintptr_t>(client + Offsets::dwLocalPlayerController);

    auto currentLocalPawn = reinterpret_cast<C_CSPlayerPawn*>(localPawnAddr);
    auto currentLocalCtrl = reinterpret_cast<C_CSPlayerController*>(localCtrlAddr);

    std::vector<Entity_t> temp;
    for (int i = 0; i < 64; i++)
    {
        uintptr_t listEntry = Utils::SafeRead<uintptr_t>(listPtr + ((8 * (i & 0x7FFF) >> 9) + 16));
        if (!Utils::IsValidPtr(listEntry))
            continue;

        uintptr_t controllerPtr = Utils::SafeRead<uintptr_t>(listEntry + 112 * (i & 0x1FF));
        if (!Utils::IsValidPtr(controllerPtr))
            continue;

        auto controller = reinterpret_cast<C_CSPlayerController*>(controllerPtr);
        
        // Use direct SafeRead instead of Member Functions for high-speed stability
        uint32_t pawnHandle = Utils::SafeRead<uint32_t>(controllerPtr + Offsets::m_hPlayerPawn);
        if (pawnHandle == 0xFFFFFFFF)
            continue;

        uintptr_t pawnListPtr = Utils::SafeRead<uintptr_t>(entityListAddress);
        uintptr_t pawnListEntry = Utils::SafeRead<uintptr_t>(pawnListPtr + (8 * ((pawnHandle & 0x7FFF) >> 9) + 16));
        if (!Utils::IsValidPtr(pawnListEntry))
            continue;

        uintptr_t pawnPtr = Utils::SafeRead<uintptr_t>(pawnListEntry + 112 * (pawnHandle & 0x1FF));
        if (!Utils::IsValidPtr(pawnPtr))
            continue;

        auto pawn = reinterpret_cast<C_CSPlayerPawn*>(pawnPtr);
        if (!pawn) continue;

        // Verify team using direct read (uint8_t as per schema)
        uint8_t pawnTeam = Utils::SafeRead<uint8_t>(pawnPtr + Offsets::m_iTeamNum);
        if (pawnTeam < 2 || pawnTeam > 3) continue; // Sane range (T=2, CT=3)

        Entity_t ent{};
        ent.controller = controller;
        ent.pawn = pawn;
        ent.index = i;
        
        // Safe Team Check
        uint8_t localTeam = 0;
        if (currentLocalPawn) localTeam = Utils::SafeRead<uint8_t>(localPawnAddr + Offsets::m_iTeamNum);
        ent.isEnemy = (localTeam != 0 && pawnTeam != localTeam);

        temp.push_back(ent);
    }

    entities = std::move(temp);
    localPawn = currentLocalPawn;
    localController = currentLocalCtrl;
}

void EntityManager::Update()
{
    UpdateInternal();
}

C_BaseEntity* EntityManager::GetEntityFromHandle(uint32_t handle)
{
    if (!handle || handle == 0xFFFFFFFF || !entityListAddress)
        return nullptr;

    __try {
        uintptr_t listPtr = Utils::SafeRead<uintptr_t>(entityListAddress);
        if (!Utils::IsValidPtr(listPtr))
            return nullptr;

        // Correct offset calculation (8 * (handle >> 9) + 16)
        uintptr_t entry = Utils::SafeRead<uintptr_t>(listPtr + (8 * ((handle & 0x7FFF) >> 9) + 16));
        if (!Utils::IsValidPtr(entry))
            return nullptr;

        // Entity pointer within the entry (112 * (handle & 0x1FF))
        uintptr_t entPtr = Utils::SafeRead<uintptr_t>(entry + (112 * (handle & 0x1FF)));
        if (!Utils::IsValidPtr(entPtr))
            return nullptr;

        return reinterpret_cast<C_BaseEntity*>(entPtr);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

GlobalVars* EntityManager::GetGlobalVars()
{
    if (!globalVarsAddress) return nullptr;
    uintptr_t addr = Utils::SafeRead<uintptr_t>(globalVarsAddress);
    return reinterpret_cast<GlobalVars*>(addr);
}

C_CSPlayerPawn* EntityManager::GetLocalPawn()
{
    std::shared_lock lock(mutex);
    return localPawn;
}

C_CSPlayerController* EntityManager::GetLocalController()
{
    std::shared_lock lock(mutex);
    return localController;
}

std::vector<Entity_t> EntityManager::GetEntities()
{
    std::shared_lock lock(mutex);
    return entities; // Returns a copy
}
