#pragma once

#include "app_indexer.hpp"
#include <mutex>
#include <optional>
#include <thread>

// One worker publishes complete indexes. Only the UI thread replaces active results.
class IndexWatcher
{
public:
    IndexWatcher(void* window, ProgramFolders folders = programFolders(), bool includePackaged = true);
    std::optional<std::vector<Application>> takeUpdate();
    void stop();

private:
    std::mutex mutex;
    std::optional<std::vector<Application>> pending;
    std::jthread worker;
};
