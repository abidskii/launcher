#pragma once

#include <compare>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>

struct Usage
{
    std::uint64_t count = 0;
    std::int64_t lastLaunchMs = 0;
    auto operator<=>(const Usage&) const = default;
};

class UsageHistory
{
public:
    UsageHistory();
    explicit UsageHistory(std::filesystem::path file);
    Usage lookup(const std::wstring& shortcut) const;
    // A failed write leaves the new ranking available for this session.
    bool recordLaunch(const std::wstring& shortcut);

private:
    std::filesystem::path file;
    std::unordered_map<std::wstring, Usage> entries;
    bool save() const;
};
