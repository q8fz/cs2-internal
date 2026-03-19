#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Esp.h"
#include "../../../sdk/entity/EntityManager.h"
#include "../../../sdk/utils/Utils.h"
#include "../../../sdk/utils/Globals.h"
#include "../../../sdk/memory/PatternScan.h"
#include "../../../../ext/imgui/imgui.h"
#include <algorithm>
#include <limits>

static void RenderInternal()
{
    if (!Globals::esp_enabled)
        return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const float sw = ImGui::GetIO().DisplaySize.x;
    const float sh = ImGui::GetIO().DisplaySize.y;

    if (sw <= 0 || sh <= 0)
        return;

    auto entities = EntityManager::Get().GetEntities();
    C_CSPlayerPawn* localPawn = EntityManager::Get().GetLocalPawn();
    if (!localPawn)
        return;

    const ImU32 boxCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
        Globals::esp_box_color[0], Globals::esp_box_color[1],
        Globals::esp_box_color[2], Globals::esp_box_color[3]
    ));
    const ImU32 skelCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
        Globals::esp_skeleton_color[0], Globals::esp_skeleton_color[1],
        Globals::esp_skeleton_color[2], Globals::esp_skeleton_color[3]
    ));
    const ImU32 nameCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
        Globals::esp_name_color[0], Globals::esp_name_color[1],
        Globals::esp_name_color[2], Globals::esp_name_color[3]
    ));

    for (const auto& ent : entities)
    {
        C_CSPlayerPawn* pawn = ent.pawn;
        if (!Utils::IsValidPtr(reinterpret_cast<uintptr_t>(pawn))) continue;
        if (!Utils::SafeAlive(pawn)) continue;

        int team = Utils::SafeTeam(pawn);
        int localTeam = Utils::SafeTeam(localPawn);
        
        if (!Globals::esp_teammates && team == localTeam)
            continue;

        Vector origin = Utils::SafeRead<Vector>(reinterpret_cast<uintptr_t>(pawn) + Offsets::m_vOldOrigin);
        Vector headPos = Utils::GetBonePos(pawn, BoneID::Head);
        
        if (headPos.IsZero())
        {
            headPos = origin;
            headPos.z += 72.0f; // Fake head height
        }
        else
        {
            headPos.z += 7.0f; 
        }

        Vector sHead, sFoot;
        if (Utils::WorldToScreen(headPos, sHead, (float*)Globals::ViewMatrix, sw, sh) &&
            Utils::WorldToScreen(origin, sFoot, (float*)Globals::ViewMatrix, sw, sh))
        {
            float height = sFoot.y - sHead.y;
            float width = height / 1.8f; 
            float x = sHead.x - width / 2.0f;
            float y = sHead.y;

            if (Globals::esp_box)
            {
                dl->AddRect({ x - 1, y - 1 }, { x + width + 1, y + height + 1 }, IM_COL32(0, 0, 0, 150));
                dl->AddRect({ x, y }, { x + width, y + height }, boxCol, 0, 0, Globals::esp_box_thickness);
                dl->AddRect({ x + 1, y + 1 }, { x + width - 1, y + height - 1 }, IM_COL32(0, 0, 0, 150));
            }

            if (Globals::esp_health)
            {
                int health = Utils::SafeRead<int>(reinterpret_cast<uintptr_t>(pawn) + Offsets::m_iHealth, 100);
                float hpFrac = std::clamp(health / 100.f, 0.f, 1.f);
                dl->AddRectFilled({ x - 6, y - 1 }, { x - 2, y + height + 1 }, IM_COL32(0, 0, 0, 150));
                dl->AddRectFilled({ x - 5, y + height - (height * hpFrac) }, { x - 3, y + height }, IM_COL32(0, 255, 0, 255));
            }

            if (Globals::esp_name && ent.controller)
            {
                // CUtlString: The actual string pointer is at offset 0x0 of the member
                uintptr_t nameBufferPtr = Utils::SafeRead<uintptr_t>(reinterpret_cast<uintptr_t>(ent.controller) + Offsets::m_iszPlayerName);
                
                if (Utils::IsValidPtr(nameBufferPtr))
                {
                    char buf[64];
                    if (Utils::SafeReadString(nameBufferPtr, buf, 64))
                    {
                        ImVec2 ts = ImGui::CalcTextSize(buf);
                        dl->AddText({ x + (width - ts.x) * 0.5f, y - ts.y - 2 }, nameCol, buf);
                    }
                }
            }

            if (Globals::esp_skeleton)
            {
                for (const auto& conn : Bones::connections)
                {
                    Vector b1 = Utils::GetBonePos(pawn, conn.bone1);
                    Vector b2 = Utils::GetBonePos(pawn, conn.bone2);
                    Vector sb1, sb2;
                    if (Utils::WorldToScreen(b1, sb1, (float*)Globals::ViewMatrix, sw, sh) &&
                        Utils::WorldToScreen(b2, sb2, (float*)Globals::ViewMatrix, sw, sh))
                    {
                        dl->AddLine({ sb1.x, sb1.y }, { sb2.x, sb2.y }, skelCol, Globals::esp_skeleton_thickness);
                    }
                }
            }
        }
    }
}

void ESP::Render()
{
    __try
    {
        RenderInternal();
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}
