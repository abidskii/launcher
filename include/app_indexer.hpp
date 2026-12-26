#pragma once

#include <string>
#include <vector>
#include <filesystem>

struct Application
{
    std::string name; // UTF-8 for Raylib
    std::wstring path;
    std::vector<std::wstring> duplicatePaths;
};

using ProgramFolders = std::vector<std::filesystem::path>;
ProgramFolders programFolders();
std::vector<Application> indexApplications(const ProgramFolders& folders = programFolders());
