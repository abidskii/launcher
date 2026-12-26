#pragma once

#include <string>
#include <vector>
#include <filesystem>

inline constexpr wchar_t appsFolderPrefix[] = L"shell:AppsFolder\\";

struct Application
{
    std::string name; // UTF-8 for Raylib
    std::wstring path; // Shortcut path or shell:AppsFolder\ followed by a packaged app ID.
    std::vector<std::wstring> duplicatePaths;
};

using ProgramFolders = std::vector<std::filesystem::path>;
ProgramFolders programFolders();
std::vector<Application> indexApplications(const ProgramFolders& folders = programFolders(),
                                           bool includePackaged = true);
