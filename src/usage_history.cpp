#include "usage_history.hpp"
#include <windows.h>
#include <shlobj.h>
#include <chrono>
#include <fstream>
#include <sstream>
#include <utility>

namespace fs = std::filesystem;

static fs::path historyFile()
{
    PWSTR folder = nullptr;
    fs::path file;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &folder)))
        file = fs::path(folder) / L"Launcher" / L"usage.tsv";
    CoTaskMemFree(folder);
    return file;
}

UsageHistory::UsageHistory() : UsageHistory(historyFile()) {}

UsageHistory::UsageHistory(fs::path path) : file(std::move(path))
{
    std::ifstream input(file);
    std::string line;
    while (std::getline(input, line))
    {
        std::istringstream row(line);
        Usage usage;
        if (line.empty() || line.front() == '-' || !(row >> usage.count) || row.get() != '\t'
            || !(row >> usage.lastLaunchMs) || row.get() != '\t' || !usage.count || usage.lastLaunchMs < 0)
            continue;
        std::string name;
        if (!std::getline(row, name) || name.empty())
            continue;
        try
        {
            entries[fs::path(std::u8string(name.begin(), name.end())).native()] = usage;
        }
        catch (const std::system_error&)
        {
            // Skip a damaged UTF-8 path without losing the rest of the history.
        }
    }
}

Usage UsageHistory::lookup(const std::wstring& shortcut) const
{
    const auto it = entries.find(shortcut);
    return it == entries.end() ? Usage{} : it->second;
}

bool UsageHistory::recordLaunch(const std::wstring& shortcut)
{
    auto& usage = entries[shortcut];
    ++usage.count;
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    usage.lastLaunchMs = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    return save();
}

bool UsageHistory::save() const
{
    if (file.empty())
        return false;
    std::error_code error;
    if (file.has_parent_path())
        fs::create_directories(file.parent_path(), error);
    if (error)
        return false;

    // Replace the previous snapshot only after the entire write succeeds.
    auto temp = file;
    temp += L".tmp";
    std::ofstream output(temp);
    if (!output)
        return false;
    for (const auto& [shortcut, usage] : entries)
    {
        const auto name = fs::path(shortcut).u8string();
        output << usage.count << '\t' << usage.lastLaunchMs << '\t'
               << std::string(name.begin(), name.end()) << '\n';
    }
    output.close();
    if (output && MoveFileExW(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING))
        return true;
    fs::remove(temp, error);
    return false;
}
