#pragma once
#include <string>
#include <vector>
#include <filesystem>

namespace Config
{
    void Save(std::string name);
    void Load(std::string name);
    void Delete(std::string name);
    void Refresh();
    
    inline std::vector<std::string> configs;
    inline std::string current_config = "";
    
    std::filesystem::path GetConfigPath();
}
