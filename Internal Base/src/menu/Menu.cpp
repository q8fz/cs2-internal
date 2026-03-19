#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <string>
#include <vector>
#include <ctime>
#include "Menu.h"
#include "../../ext/imgui/imgui.h"
#include "../../ext/imgui/imgui_internal.h"
#include "../../ext/imgui/custom.h"
#include "../../ext/imgui/globals.h"
#include "../../ext/imgui/bytearray.h"
#include "../sdk/utils/Globals.h"
#include "../sdk/utils/Config.h"
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")

using Microsoft::WRL::ComPtr;

extern "C" IMAGE_DOS_HEADER __ImageBase;

extern ImFont* poppins;
extern ImFont* font_icon;

extern ID3D11ShaderResourceView* logo;
extern ID3D11ShaderResourceView* logotwo;
extern ID3D11ShaderResourceView* foto_user;

extern char discord_username[64];
extern char expiry_date[64];
extern ID3D11ShaderResourceView* logo_png;

static bool LoadTextureFromMemory(ID3D11Device* device, unsigned char* data, size_t size, ID3D11ShaderResourceView** out_srv)
{
    // Simplified WIC texture loader
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
        return false;

    ComPtr<IWICStream> stream;
    if (FAILED(factory->CreateStream(&stream)))
        return false;

    if (FAILED(stream->InitializeFromMemory(data, (DWORD)size)))
        return false;

    ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder)))
        return false;

    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame)))
        return false;

    ComPtr<IWICFormatConverter> converter;
    if (FAILED(factory->CreateFormatConverter(&converter)))
        return false;

    if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
        return false;

    UINT width, height;
    converter->GetSize(&width, &height);

    std::vector<unsigned char> pixels(width * height * 4);
    if (FAILED(converter->CopyPixels(nullptr, width * 4, (UINT)pixels.size(), pixels.data())))
        return false;

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA subData{};
    subData.pSysMem = pixels.data();
    subData.SysMemPitch = width * 4;

    ComPtr<ID3D11Texture2D> texture;
    if (FAILED(device->CreateTexture2D(&desc, &subData, &texture)))
        return false;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    return SUCCEEDED(device->CreateShaderResourceView(texture.Get(), &srvDesc, out_srv));
}

static bool LoadTextureFromFile(ID3D11Device* device, const char* filename, ID3D11ShaderResourceView** out_srv)
{
    HANDLE hFile = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    DWORD fileSize = GetFileSize(hFile, NULL);
    if (fileSize == INVALID_FILE_SIZE) { CloseHandle(hFile); return false; }

    std::vector<unsigned char> buffer(fileSize);
    DWORD bytesRead;
    if (!ReadFile(hFile, buffer.data(), fileSize, &bytesRead, NULL)) { CloseHandle(hFile); return false; }
    CloseHandle(hFile);

    return LoadTextureFromMemory(device, buffer.data(), fileSize, out_srv);
}

void Menu::Initialize(ID3D11Device* device)
{
    static bool initialized = false;
    if (initialized) return;

    // Initialize COM for WIC
    CoInitialize(nullptr);

    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig font_config;
    font_config.PixelSnapH = true;
    font_config.OversampleH = 1;
    font_config.OversampleV = 1;

    static const ImWchar ranges[] = { 0x0020, 0x00FF, 0 };

    io.Fonts->AddFontFromMemoryTTF(poppin_font, sizeof(poppin_font), 16, &font_config, ranges);
    font_icon = io.Fonts->AddFontFromMemoryTTF(icon_font, sizeof(icon_font), 25.0f, &font_config, ranges);
    poppins = io.Fonts->AddFontFromMemoryTTF(poppin_font, sizeof(poppin_font), 25.0f, &font_config, ranges);

    const char* logo_paths[] = {
        "Logo.png",
        "logo.png"
    };

    // Load static textures
    LoadTextureFromMemory(device, logo_one, sizeof(logo_one), &logo);
    LoadTextureFromMemory(device, logo_two, sizeof(logo_two), &logotwo);

    // Get Windows Username
    DWORD size = sizeof(discord_username);
    GetUserNameA(discord_username, &size);

    // Get Current Date
    time_t now = time(0);
    struct tm tstruct;
    localtime_s(&tstruct, &now);
    strftime(expiry_date, sizeof(expiry_date), "%Y-%m-%d", &tstruct);

    IsOpen = true; // Show menu on injection
    initialized = true;
}

void Menu::Render()
{
    if (!IsOpen) return;

    static float open_alpha = 0.0f;
    open_alpha = ImLerp(open_alpha, IsOpen ? 1.0f : 0.0f, 0.05f * (1.0f - ImGui::GetIO().DeltaTime));

    if (open_alpha < 0.01f) return;

    // Sync custom accent color
    for (int i = 0; i < 4; i++) accent_colour[i] = Globals::menu_accent_color[i];

    auto& style = ImGui::GetStyle();
    
    // Apply accent color to "everything"
    ImVec4 accent = ImVec4(Globals::menu_accent_color[0], Globals::menu_accent_color[1], Globals::menu_accent_color[2], Globals::menu_accent_color[3]);
    style.Colors[ImGuiCol_CheckMark] = accent;
    style.Colors[ImGuiCol_SliderGrab] = accent;
    style.Colors[ImGuiCol_SliderGrabActive] = accent;
    style.Colors[ImGuiCol_Header] = accent;
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(accent.x, accent.y, accent.z, 0.7f);
    style.Colors[ImGuiCol_HeaderActive] = accent;
    style.Colors[ImGuiCol_Button] = ImVec4(0.12f, 0.12f, 0.12f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(accent.x, accent.y, accent.z, 0.4f);
    style.Colors[ImGuiCol_ButtonActive] = accent;
    style.Colors[ImGuiCol_Border] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
    style.FrameBorderSize = 1.0f;

    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.10f, 0.10f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.13f, 0.13f, 0.13f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.16f, 0.16f, 0.16f, 1.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, open_alpha);

    style.FramePadding = ImVec2(1, 0);
    style.FrameRounding = 3;
    style.WindowBorderSize = 0;
    style.ScrollbarRounding = 3;
    style.ScrollbarSize = 5;

    ImGui::SetNextWindowSize(ImVec2(838, 535));
    ImGui::Begin("Internal", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(Globals::menu_text_main_color[0], Globals::menu_text_main_color[1], Globals::menu_text_main_color[2], Globals::menu_text_main_color[3] * open_alpha));
        ImVec2 p = ImGui::GetWindowPos();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        static int m_tabs = 0;

        // Backgrounds
        draw->AddRectFilled(p, ImVec2(p.x + 838, p.y + 535), ImColor(Globals::menu_bg_color[0], Globals::menu_bg_color[1], Globals::menu_bg_color[2], Globals::menu_bg_color[3] * open_alpha), 10.f);
        draw->AddRectFilled(p, ImVec2(p.x + 160, p.y + 535), ImColor(Globals::menu_sidebar_color[0], Globals::menu_sidebar_color[1], Globals::menu_sidebar_color[2], Globals::menu_sidebar_color[3] * open_alpha), 10.f, ImDrawCornerFlags_Left);

        // Sidebar Headers and Tabs
        ImColor mutedCol = ImColor(Globals::menu_text_muted_color[0], Globals::menu_text_muted_color[1], Globals::menu_text_muted_color[2], Globals::menu_text_muted_color[3] * open_alpha);
        
        draw->AddText(poppins, 17, ImVec2(p.x + 13, p.y + 20), mutedCol, "Aimbot");
        ImGui::SetCursorPos(ImVec2(13, 38));
        if (ImGui::Rendertab("r", "Legit Bot", !m_tabs)) m_tabs = 0;

        draw->AddText(poppins, 17, ImVec2(p.x + 13, p.y + 79), mutedCol, "Visuals");
        ImGui::SetCursorPos(ImVec2(13, 97));
        if (ImGui::Rendertab("x", "Players", m_tabs == 3)) m_tabs = 3;
        ImGui::SetCursorPos(ImVec2(13, 134));
        if (ImGui::Rendertab("v", "View", m_tabs == 5)) m_tabs = 5;

        draw->AddText(poppins, 17, ImVec2(p.x + 13, p.y + 175), mutedCol, "Miscellaneous");
        ImGui::SetCursorPos(ImVec2(13, 193));
        if (ImGui::Rendertab("z", "Main", m_tabs == 6)) m_tabs = 6;
        ImGui::SetCursorPos(ImVec2(13, 230));
        if (ImGui::Rendertab("c", "Configs", m_tabs == 8)) {
            if (m_tabs != 8) {
                m_tabs = 8;
                Config::Refresh();
            }
        }

        // Content

        // Main Content Area
        ImGui::SetCursorPos(ImVec2(185, 40));
        ImGui::BeginGroup();
        {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(Globals::menu_child_bg_color[0], Globals::menu_child_bg_color[1], Globals::menu_child_bg_color[2], Globals::menu_child_bg_color[3] * open_alpha));
            ImGui::Indent(10.0f);
            switch (m_tabs)
            {
            case 0: // Legit Bot
                ImGui::MenuChild("Aimbot", ImVec2(300, 450));
                {
                    ImGui::Checkbox("Enable Aimbot", &Globals::aim_enabled);
                    
                    static bool waiting_for_key = false;
                    auto GetKeyName = [](int vk) -> std::string {
                        if (vk == VK_LMENU) return "ALT";
                        if (vk == VK_LBUTTON) return "Mouse 1";
                        if (vk == VK_RBUTTON) return "Mouse 2";
                        if (vk == VK_MBUTTON) return "Mouse 3";
                        if (vk == VK_XBUTTON1) return "Mouse 4";
                        if (vk == VK_XBUTTON2) return "Mouse 5";
                        if (vk == VK_SHIFT || vk == VK_LSHIFT) return "SHIFT";
                        if (vk == VK_CONTROL || vk == VK_LCONTROL) return "CTRL";
                        char name[64];
                        if (GetKeyNameTextA(MapVirtualKeyA(vk, MAPVK_VK_TO_VSC) << 16, name, 64)) return name;
                        return "Key " + std::to_string(vk);
                    };

                    ImGui::SameLine(180);
                    char key_buf[64];
                    sprintf(key_buf, "%s##aimkey", waiting_for_key ? "..." : GetKeyName(Globals::aim_key).c_str());
                    
                    if (ImGui::Button(key_buf, ImVec2(80, 20))) waiting_for_key = true;
                    
                    if (waiting_for_key) {
                        for (int i = 0x01; i < 0xFE; i++) {
                            if (GetAsyncKeyState(i) & 0x8000) { Globals::aim_key = i; waiting_for_key = false; break; }
                        }
                    }

                    ImGui::Checkbox("Visibility Check", &Globals::aim_vis_check);
                    ImGui::Checkbox("Aimlock", &Globals::aim_persistent);
                    ImGui::Checkbox("Draw FOV", &Globals::aim_draw_fov);
                    ImGui::SameLine(250);
                    ImGui::ColorEdit4("##FOVColor", Globals::aim_fov_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                    
                    ImGui::SliderFloat("FOV", &Globals::aim_fov, 0.f, 180.f, "%.1f");
                    ImGui::SliderFloat("Smoothing", &Globals::aim_smoothing, 1.f, 20.f, "%.1f");
                    
                    const char* hitboxes[] = { "Head", "Neck", "Chest", "Lower Chest", "Upper Chest" };
                    ImGui::SetNextItemWidth(200);
                    ImGui::Combo("Hitbox", &Globals::aim_hitbox, hitboxes, IM_ARRAYSIZE(hitboxes));
                }
                ImGui::EndChild();

                ImGui::SameLine(330);

                ImGui::MenuChild("Triggerbot", ImVec2(300, 450));
                {
                    ImGui::Checkbox("Enable Triggerbot", &Globals::trigger_enabled);

                    static bool waiting_for_trigger_key = false;
                    auto GetKeyName = [](int vk) -> std::string {
                        if (vk == VK_XBUTTON1) return "Mouse 4";
                        if (vk == VK_XBUTTON2) return "Mouse 5";
                        if (vk == VK_MBUTTON) return "Mouse 3";
                        if (vk == VK_LSHIFT) return "LSHIFT";
                        if (vk == VK_LMENU) return "ALT";
                        char name[64];
                        if (GetKeyNameTextA(MapVirtualKeyA(vk, MAPVK_VK_TO_VSC) << 16, name, 64)) return name;
                        return "Key " + std::to_string(vk);
                    };

                    ImGui::SameLine(180);
                    char trg_key_buf[64];
                    sprintf(trg_key_buf, "%s##trgkey", waiting_for_trigger_key ? "..." : GetKeyName(Globals::trigger_key).c_str());

                    if (ImGui::Button(trg_key_buf, ImVec2(80, 20))) waiting_for_trigger_key = true;

                    if (waiting_for_trigger_key) {
                        for (int i = 0x01; i < 0xFE; i++) {
                            if (GetAsyncKeyState(i) & 0x8000) { Globals::trigger_key = i; waiting_for_trigger_key = false; break; }
                        }
                    }

                    ImGui::SliderFloat("Trigger FOV", &Globals::trigger_fov, 0.f, 30.f, "%.1f");
                    ImGui::SliderFloat("Shot Delay", &Globals::trigger_delay, 0.f, 500.f, "%.0f ms");

                    ImGui::Checkbox("Draw FOV", &Globals::trigger_draw_fov);
                    ImGui::SameLine(250);
                    ImGui::ColorEdit4("##TriggerFOVColor", Globals::trigger_fov_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);

                    ImGui::Separator();
                    ImGui::Text("Adaptive Recoil Control");
                    ImGui::Checkbox("Enable RCS", &Globals::rcs_enabled);
                    ImGui::SliderFloat("Recoil Reduction", &Globals::rcs_amount, 0.0f, 1.0f, "%.2f");
                    ImGui::SliderFloat("RCS Calibration", &Globals::rcs_calibration, 0.1f, 3.0f, "%.2f");
                    ImGui::TextDisabled("Smart Detection: Enabled");
                }
                ImGui::EndChild();
                break;
            case 3: // Players (Visuals)
                ImGui::MenuChild("Players ESP", ImVec2(300, 450));
                {
                    ImGui::Checkbox("Enable ESP", &Globals::esp_enabled);
                    ImGui::Separator();
                    
                    ImGui::Checkbox("Box", &Globals::esp_box);
                    ImGui::SameLine(250); ImGui::ColorEdit4("##BoxColor", Globals::esp_box_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);

                    ImGui::Checkbox("Skeleton", &Globals::esp_skeleton);
                    ImGui::SameLine(250); ImGui::ColorEdit4("##SkelColor", Globals::esp_skeleton_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);

                    ImGui::Checkbox("Name", &Globals::esp_name);
                    ImGui::Checkbox("Health Bar", &Globals::esp_health);
                    ImGui::Checkbox("Show Teammates (FFA)", &Globals::esp_teammates);
                    
                    ImGui::Separator();
                    ImGui::Checkbox("Glow", &Globals::glow_enabled);
                    ImGui::SameLine(250); ImGui::ColorEdit4("##GlowColor", Globals::glow_color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                    ImGui::Checkbox("Glow Dead Bodies", &Globals::glow_dead);

                }
                ImGui::EndChild();
                break;
                ImGui::EndChild();
                break;
            case 5: // View
                ImGui::MenuChild("Camera & View", ImVec2(300, 450));
                {
                    ImGui::Checkbox("Override FOV", &Globals::visuals_fov_enabled);
                    ImGui::SliderFloat("Field of View", &Globals::visuals_fov, 60.f, 140.f, "%.0f");
                }
                ImGui::EndChild();
                break;
            case 6: // Miscellaneous -> Main
                ImGui::MenuChild("Main Features", ImVec2(300, 450));
                {
                    ImGui::Text("Menu Aesthetics");
                    ImGui::Separator();
                    
                    struct ColorSetting { const char* label; float* color; };
                    ColorSetting colors[] = {
                        {"Accent Color", Globals::menu_accent_color},
                        {"Background", Globals::menu_bg_color},
                        {"Sidebar", Globals::menu_sidebar_color},
                        {"Child Window", Globals::menu_child_bg_color},
                        {"Text (Main)", Globals::menu_text_main_color},
                        {"Text (Muted)", Globals::menu_text_muted_color}
                    };

                    for (auto& cs : colors) {
                        ImGui::Text(cs.label);
                        ImGui::SameLine(250);
                        ImGui::ColorEdit4((std::string("##") + cs.label).c_str(), cs.color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
                    }

                    ImGui::Spacing();
                    ImGui::Text("Interaction");
                    ImGui::Separator();

                    static bool waiting_for_menu_key = false;
                    auto GetKeyName = [](int vk) -> std::string {
                        if (vk == VK_INSERT) return "INS";
                        if (vk == VK_HOME) return "HOME";
                        if (vk == VK_F1) return "F1";
                        if (vk == 0) return "NONE";
                        char name[64];
                        if (GetKeyNameTextA(MapVirtualKeyA(vk, MAPVK_VK_TO_VSC) << 16, name, 64)) return name;
                        return "Key " + std::to_string(vk);
                    };

                    ImGui::Text("Menu Key");
                    ImGui::SameLine(200);
                    char key_buf[64];
                    sprintf(key_buf, "%s##menukey", waiting_for_menu_key ? "..." : GetKeyName(Globals::menu_key).c_str());
                    if (ImGui::Button(key_buf, ImVec2(80, 20))) waiting_for_menu_key = true;

                    if (waiting_for_menu_key) {
                        for (int i = 0x01; i < 0xFE; i++) {
                            if (GetAsyncKeyState(i) & 0x8000) { Globals::menu_key = i; waiting_for_menu_key = false; break; }
                        }
                    }

                }
                ImGui::EndChild();
                break;
            case 8: // Configs
                ImGui::MenuChild("Configuration", ImVec2(300, 450));
                {
                    static char cfg_name[64] = "";
                    ImGui::Text("Create New");
                    ImGui::Separator();
                    ImGui::InputTextWithHint("##cfg_name", "Config Name", cfg_name, 64);
                    if (ImGui::Button("Create/Save", ImVec2(280, 25))) Config::Save(cfg_name);
                    
                    ImGui::Separator();
                    ImGui::Text("Saved Configs");
                    
                    static int selected_cfg = -1;
                    
                    // Solid-Alpha Guard (Fixes transparency glitch in rounded elements)
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.10f, 0.10f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.25f, 0.25f, 0.25f, 1.0f));
                    
                    if (ImGui::BeginChild("##cfg_list", ImVec2(280, 180), true)) {
                        for (int i = 0; i < (int)Config::configs.size(); i++) {
                            if (ImGui::Selectable(Config::configs[i].c_str(), selected_cfg == i)) selected_cfg = i;
                        }
                        ImGui::EndChild();
                    }
                    ImGui::PopStyleColor(2);
                    ImGui::PopStyleVar(1);
                    
                    if (selected_cfg != -1 && selected_cfg < (int)Config::configs.size()) {
                        if (ImGui::Button("Load", ImVec2(138, 25))) Config::Load(Config::configs[selected_cfg]);
                        ImGui::SameLine();
                        if (ImGui::Button("Save", ImVec2(138, 25))) Config::Save(Config::configs[selected_cfg]);
                        if (ImGui::Button("Delete", ImVec2(280, 25))) { Config::Delete(Config::configs[selected_cfg]); selected_cfg = -1; }
                    }
                    
                    if (ImGui::Button("Refresh List", ImVec2(280, 25))) Config::Refresh();
                }
                ImGui::EndChild();
                break;
            default:
                ImGui::MenuChild("Features", ImVec2(300, 450));
                {
                    ImGui::Text("This feature is currently under development.");
                    ImGui::Separator();
                    ImGui::Text("Stay tuned!");
                }
                ImGui::EndChild();
                break;
            }
            ImGui::Unindent(10.0f);
            ImGui::PopStyleColor();
        }
        ImGui::EndGroup();
        ImGui::PopStyleColor(); // Pop ImGuiCol_Text
    }
    ImGui::End();

    ImGui::PopStyleVar();
}