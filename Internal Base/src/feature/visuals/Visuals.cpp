#include <string>
#include "Visuals.h"
#include "esp/Esp.h"
#include "enemycounter/EnemyCounter.h"
#include "../../ext/imgui/imgui.h"
#include "../../sdk/utils/Globals.h"
#include "../../sdk/memory/Offsets.h"
#include "../../sdk/memory/PatternScan.h"
#include "../../sdk/entity/EntityManager.h"
#include "../../sdk/utils/Utils.h"

static void RenderInternal()
{
    ESP::Render();

    if (Globals::aim_draw_fov && Globals::aim_enabled)
    {
        // Use fixed reference (90.0f) for the drawing calculation so the circle stays constant on screen
        float referenceFov = 90.0f; 
        ImGui::GetBackgroundDrawList()->AddCircle(
            ImVec2(Globals::ScreenWidth / 2.f, Globals::ScreenHeight / 2.f),
            Globals::aim_fov * (Globals::ScreenHeight / referenceFov), 
            ImGui::ColorConvertFloat4ToU32(*(ImVec4*)Globals::aim_fov_color),
            64,
            1.0f
        );
    }

    if (Globals::trigger_draw_fov && Globals::trigger_enabled)
    {
        float referenceFov = 90.0f; 
        ImGui::GetBackgroundDrawList()->AddCircle(
            ImVec2(Globals::ScreenWidth / 2.f, Globals::ScreenHeight / 2.f),
            Globals::trigger_fov * (Globals::ScreenHeight / referenceFov), 
            ImGui::ColorConvertFloat4ToU32(*(ImVec4*)Globals::trigger_fov_color),
            64,
            1.0f
        );
    }

    if (Globals::glow_enabled)
    {
        auto entities = EntityManager::Get().GetEntities();
        for (const auto& entity : entities)
        {
            if (!Utils::IsValidPtr(reinterpret_cast<uintptr_t>(entity.pawn))) continue;
            if (!Globals::esp_teammates && !entity.isEnemy) continue;
            if (!Utils::SafeAlive(entity.pawn) && !Globals::glow_dead) continue;

            // CGlowProperty struct access (embedded)
            uintptr_t glowProperty = reinterpret_cast<uintptr_t>(entity.pawn) + Offsets::m_Glow;
            
            // Set m_fGlowColor (Vector at 0x8)
            Utils::SafeWrite<float>(glowProperty + 0x8, Globals::glow_color[0]);
            Utils::SafeWrite<float>(glowProperty + 0xC, Globals::glow_color[1]);
            Utils::SafeWrite<float>(glowProperty + 0x10, Globals::glow_color[2]);

            // Set m_glowColorOverride (Color at 0x40) - Using 4-byte RGBA
            uint8_t r = static_cast<uint8_t>(Globals::glow_color[0] * 255.0f);
            uint8_t g = static_cast<uint8_t>(Globals::glow_color[1] * 255.0f);
            uint8_t b = static_cast<uint8_t>(Globals::glow_color[2] * 255.0f);
            uint8_t a = static_cast<uint8_t>(Globals::glow_color[3] * 255.0f);
            uint32_t color = r | (g << 8) | (b << 16) | (a << 24); // RGBA format
            Utils::SafeWrite<uint32_t>(glowProperty + Offsets::m_glowColorOverride, color);
            
            // Set range to ensure it's visible always
            Utils::SafeWrite<int>(glowProperty + 0x38, 10000); // m_nGlowRange (int32)
            Utils::SafeWrite<int>(glowProperty + 0x3C, 0);     // m_nGlowRangeMin

            // Set flags
            Utils::SafeWrite<int>(glowProperty + Offsets::m_iGlowType, 3); // Outline
            Utils::SafeWrite<bool>(glowProperty + 0x50, true); // m_bEligibleForScreenHighlight
            Utils::SafeWrite<bool>(glowProperty + Offsets::m_bGlowing, true);
        }
    }
}

void Visuals::Render()
{
    __try
    {
        RenderInternal();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        // Fatal error in Visuals, bail safely
    }
}