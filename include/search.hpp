#pragma once

#include "app_indexer.hpp"
#include <string_view>

class UsageHistory;

// Results borrow entries from the index. Keep it alive and unchanged while using them.
std::vector<const Application*> filterApps(
    const std::vector<Application>& applications, std::string_view query,
    const UsageHistory* history = nullptr);
