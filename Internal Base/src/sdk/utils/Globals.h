#pragma once
#include <cstdint>
#include <Windows.h>

namespace Globals
{
    inline float ViewMatrix[16] = { 0.f };
    inline int ScreenWidth = 0;
    inline int ScreenHeight = 0;

    inline bool esp_enabled = false;
    inline bool esp_teammates = false;
    inline int  esp_bind = VK_F1;

    inline bool esp_box = false;
    inline float esp_box_color[4] = { 1.f, 0.f, 0.f, 1.f };
    inline float esp_box_thickness = 1.5f;

    inline bool esp_skeleton = false;
    inline float esp_skeleton_color[4] = { 1.f, 1.f, 1.f, 0.9f };
    inline float esp_skeleton_thickness = 1.8f;

    inline bool esp_name = false;
    inline float esp_name_color[4] = { 1.f, 1.f, 1.f, 1.f };

    inline bool esp_health = false;

    // Triggerbot
    inline bool trigger_enabled = false;
    inline int trigger_key = VK_XBUTTON1;
    inline float trigger_delay = 0.0f;
    inline float trigger_fov = 0.0f;
    inline bool trigger_draw_fov = false;
    inline float trigger_fov_color[4] = { 1.f, 1.f, 0.f, 0.6f };

    // RCS
    inline bool rcs_enabled = false;
    inline float rcs_amount = 0.5f;
    inline float rcs_calibration = 1.0f;

    // Aimbot
    inline bool aim_enabled = false;
    inline bool aim_vis_check = false;
    inline bool aim_persistent = false; 
    inline float aim_fov = 10.f;
    inline float aim_fov_color[4] = { 1.f, 1.f, 1.f, 0.6f };
    inline float aim_smoothing = 5.f;
    inline int aim_hitbox = 0; 
    inline int aim_key = VK_LMENU; 
    inline bool aim_draw_fov = false;

    // Glow
    inline bool glow_enabled = false;
    inline bool glow_dead = false;
    inline float glow_color[4] = { 1.f, 0.f, 1.f, 1.f };


    // Advanced Visuals
    inline bool visuals_fov_enabled = false;
    inline float visuals_fov = 90.f;

    // Menu Settings
    inline float menu_accent_color[4] = { 1.f, 0.41f, 0.71f, 1.f }; // Default Pink
    inline float menu_bg_color[4] = { 24.f / 255.f, 24.f / 255.f, 24.f / 255.f, 1.f };
    inline float menu_sidebar_color[4] = { 30.f / 255.f, 30.f / 255.f, 30.f / 255.f, 1.f };
    inline float menu_text_main_color[4] = { 1.f, 1.f, 1.f, 1.f };
    inline float menu_text_muted_color[4] = { 105.f / 255.f, 105.f / 255.f, 105.f / 255.f, 1.f };
    inline float menu_child_bg_color[4] = { 32.f / 255.f, 32.f / 255.f, 32.f / 255.f, 1.f };
    
    inline int menu_key = VK_INSERT;
    inline bool show_settings = false;
}
