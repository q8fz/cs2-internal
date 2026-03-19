#include "Config.h"
#include "Globals.h"
#include <fstream>
#include <iostream>
#include <shlobj.h>

namespace Config
{
    std::filesystem::path GetConfigPath()
    {
        char path[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, 0, path))) {
            std::filesystem::path p = path;
            p /= "UC internal";
            if (!std::filesystem::exists(p))
                std::filesystem::create_directories(p);
            return p;
        }
        return "";
    }

    void Save(std::string name)
    {
        if (name.empty()) return;
        if (name.find(".txt") == std::string::npos) name += ".txt";

        std::filesystem::path path = GetConfigPath() / name;
        std::ofstream out(path);

        if (!out.is_open()) return;

        // ESP
        out << "esp_enabled " << Globals::esp_enabled << "\n";
        out << "esp_bind " << Globals::esp_bind << "\n";
        out << "esp_box " << Globals::esp_box << "\n";
        out << "esp_box_color " << Globals::esp_box_color[0] << " " << Globals::esp_box_color[1] << " " << Globals::esp_box_color[2] << " " << Globals::esp_box_color[3] << "\n";
        out << "esp_box_thickness " << Globals::esp_box_thickness << "\n";
        out << "esp_skeleton " << Globals::esp_skeleton << "\n";
        out << "esp_skeleton_color " << Globals::esp_skeleton_color[0] << " " << Globals::esp_skeleton_color[1] << " " << Globals::esp_skeleton_color[2] << " " << Globals::esp_skeleton_color[3] << "\n";
        out << "esp_skeleton_thickness " << Globals::esp_skeleton_thickness << "\n";
        out << "esp_name " << Globals::esp_name << "\n";
        out << "esp_name_color " << Globals::esp_name_color[0] << " " << Globals::esp_name_color[1] << " " << Globals::esp_name_color[2] << " " << Globals::esp_name_color[3] << "\n";
        out << "esp_health " << Globals::esp_health << "\n";

        // Aimbot
        out << "aim_enabled " << Globals::aim_enabled << "\n";
        out << "aim_vis_check " << Globals::aim_vis_check << "\n";
        out << "aim_persistent " << Globals::aim_persistent << "\n";
        out << "aim_fov " << Globals::aim_fov << "\n";
        out << "aim_fov_color " << Globals::aim_fov_color[0] << " " << Globals::aim_fov_color[1] << " " << Globals::aim_fov_color[2] << " " << Globals::aim_fov_color[3] << "\n";
        out << "aim_smoothing " << Globals::aim_smoothing << "\n";
        out << "aim_hitbox " << Globals::aim_hitbox << "\n";
        out << "aim_key " << Globals::aim_key << "\n";
        out << "aim_draw_fov " << Globals::aim_draw_fov << "\n";

        // Glow
        out << "glow_enabled " << Globals::glow_enabled << "\n";
        out << "glow_color " << Globals::glow_color[0] << " " << Globals::glow_color[1] << " " << Globals::glow_color[2] << " " << Globals::glow_color[3] << "\n";

        // Menu colors
        out << "menu_accent_color " << Globals::menu_accent_color[0] << " " << Globals::menu_accent_color[1] << " " << Globals::menu_accent_color[2] << " " << Globals::menu_accent_color[3] << "\n";
        out << "menu_bg_color " << Globals::menu_bg_color[0] << " " << Globals::menu_bg_color[1] << " " << Globals::menu_bg_color[2] << " " << Globals::menu_bg_color[3] << "\n";
        out << "menu_sidebar_color " << Globals::menu_sidebar_color[0] << " " << Globals::menu_sidebar_color[1] << " " << Globals::menu_sidebar_color[2] << " " << Globals::menu_sidebar_color[3] << "\n";
        out << "menu_text_main_color " << Globals::menu_text_main_color[0] << " " << Globals::menu_text_main_color[1] << " " << Globals::menu_text_main_color[2] << " " << Globals::menu_text_main_color[3] << "\n";
        out << "menu_text_muted_color " << Globals::menu_text_muted_color[0] << " " << Globals::menu_text_muted_color[1] << " " << Globals::menu_text_muted_color[2] << " " << Globals::menu_text_muted_color[3] << "\n";
        out << "menu_child_bg_color " << Globals::menu_child_bg_color[0] << " " << Globals::menu_child_bg_color[1] << " " << Globals::menu_child_bg_color[2] << " " << Globals::menu_child_bg_color[3] << "\n";
        out << "menu_key " << Globals::menu_key << "\n";


        out << "visuals_fov_enabled " << Globals::visuals_fov_enabled << "\n";
        out << "visuals_fov " << Globals::visuals_fov << "\n";

        out.close();
        Refresh();
    }

    void Load(std::string name)
    {
        if (name.empty()) return;
        if (name.find(".txt") == std::string::npos) name += ".txt";

        std::filesystem::path path = GetConfigPath() / name;
        std::ifstream in(path);

        if (!in.is_open()) return;

        std::string key;
        while (in >> key)
        {
            if (key == "esp_enabled") in >> Globals::esp_enabled;
            else if (key == "esp_bind") in >> Globals::esp_bind;
            else if (key == "esp_box") in >> Globals::esp_box;
            else if (key == "esp_box_color") in >> Globals::esp_box_color[0] >> Globals::esp_box_color[1] >> Globals::esp_box_color[2] >> Globals::esp_box_color[3];
            else if (key == "esp_box_thickness") in >> Globals::esp_box_thickness;
            else if (key == "esp_skeleton") in >> Globals::esp_skeleton;
            else if (key == "esp_skeleton_color") in >> Globals::esp_skeleton_color[0] >> Globals::esp_skeleton_color[1] >> Globals::esp_skeleton_color[2] >> Globals::esp_skeleton_color[3];
            else if (key == "esp_skeleton_thickness") in >> Globals::esp_skeleton_thickness;
            else if (key == "esp_name") in >> Globals::esp_name;
            else if (key == "esp_name_color") in >> Globals::esp_name_color[0] >> Globals::esp_name_color[1] >> Globals::esp_name_color[2] >> Globals::esp_name_color[3];
            else if (key == "esp_health") in >> Globals::esp_health;
            else if (key == "aim_enabled") in >> Globals::aim_enabled;
            else if (key == "aim_vis_check") in >> Globals::aim_vis_check;
            else if (key == "aim_persistent") in >> Globals::aim_persistent;
            else if (key == "aim_fov") in >> Globals::aim_fov;
            else if (key == "aim_fov_color") in >> Globals::aim_fov_color[0] >> Globals::aim_fov_color[1] >> Globals::aim_fov_color[2] >> Globals::aim_fov_color[3];
            else if (key == "aim_smoothing") in >> Globals::aim_smoothing;
            else if (key == "aim_hitbox") in >> Globals::aim_hitbox;
            else if (key == "aim_key") in >> Globals::aim_key;
            else if (key == "aim_draw_fov") in >> Globals::aim_draw_fov;
            else if (key == "glow_enabled") in >> Globals::glow_enabled;
            else if (key == "glow_color") in >> Globals::glow_color[0] >> Globals::glow_color[1] >> Globals::glow_color[2] >> Globals::glow_color[3];
            else if (key == "menu_accent_color") in >> Globals::menu_accent_color[0] >> Globals::menu_accent_color[1] >> Globals::menu_accent_color[2] >> Globals::menu_accent_color[3];
            else if (key == "menu_bg_color") in >> Globals::menu_bg_color[0] >> Globals::menu_bg_color[1] >> Globals::menu_bg_color[2] >> Globals::menu_bg_color[3];
            else if (key == "menu_sidebar_color") in >> Globals::menu_sidebar_color[0] >> Globals::menu_sidebar_color[1] >> Globals::menu_sidebar_color[2] >> Globals::menu_sidebar_color[3];
            else if (key == "menu_text_main_color") in >> Globals::menu_text_main_color[0] >> Globals::menu_text_main_color[1] >> Globals::menu_text_main_color[2] >> Globals::menu_text_main_color[3];
            else if (key == "menu_text_muted_color") in >> Globals::menu_text_muted_color[0] >> Globals::menu_text_muted_color[1] >> Globals::menu_text_muted_color[2] >> Globals::menu_text_muted_color[3];
            else if (key == "menu_child_bg_color") in >> Globals::menu_child_bg_color[0] >> Globals::menu_child_bg_color[1] >> Globals::menu_child_bg_color[2] >> Globals::menu_child_bg_color[3];
            else if (key == "menu_key") in >> Globals::menu_key;
            else if (key == "visuals_fov_enabled") in >> Globals::visuals_fov_enabled;
            else if (key == "visuals_fov") in >> Globals::visuals_fov;
        }

        in.close();
    }

    void Delete(std::string name)
    {
        if (name.empty()) return;
        if (name.find(".txt") == std::string::npos) name += ".txt";

        std::filesystem::path path = GetConfigPath() / name;
        if (std::filesystem::exists(path))
        {
            std::filesystem::remove(path);
            Refresh();
        }
    }

    void Refresh()
    {
        configs.clear();
        std::filesystem::path path = GetConfigPath();
        if (std::filesystem::exists(path))
        {
            for (const auto& entry : std::filesystem::directory_iterator(path))
            {
                if (entry.path().extension() == ".txt")
                {
                    configs.push_back(entry.path().filename().string());
                }
            }
        }
    }
}
