#pragma once
#include <cstdint>
#include "../classes/SceneSystem.h"

namespace Interfaces
{
    inline void* m_pTraceManager = nullptr;
    inline void* fnTraceShape = nullptr;
    inline void* fnInitEntitiesOnly = nullptr;
    inline void* fnInitStandard = nullptr;
    inline ISceneSystem* m_pSceneSystem = nullptr;

    void Setup();
}
