#include "index_watcher.hpp"
#include <windows.h>
#include <utility>

IndexWatcher::IndexWatcher(void* window, ProgramFolders folders, bool includePackaged)
    : worker([this, hwnd = static_cast<HWND>(window), roots = std::move(folders), includePackaged](std::stop_token stop) {
        HANDLE cancel = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        std::vector<HANDLE> handles{cancel};
        constexpr DWORD changes = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
                                  FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE;
        for (const auto& folder : roots)
        {
            HANDLE watch = FindFirstChangeNotificationW(folder.c_str(), TRUE, changes);
            if (watch != INVALID_HANDLE_VALUE)
                handles.push_back(watch);
        }
        const auto publish = [&] {
            auto apps = indexApplications(roots, includePackaged);
            {
                std::lock_guard lock(mutex);
                pending = std::move(apps);
            }
            if (hwnd)
                PostMessageW(hwnd, WM_NULL, 0, 0);
        };

        // Register before the first scan so an install during startup isn't missed.
        publish();
        if (cancel)
        {
            std::stop_callback wake(stop, [cancel] { SetEvent(cancel); });
            DWORD delay = INFINITE;
            while (!stop.stop_requested())
            {
                DWORD event = WaitForMultipleObjects(static_cast<DWORD>(handles.size()),
                                                     handles.data(), FALSE, delay);
                if (event == WAIT_OBJECT_0 || event == WAIT_FAILED)
                    break;
                if (event == WAIT_TIMEOUT)
                {
                    publish();
                    delay = INFINITE;
                    continue;
                }
                // Group bursts of installer writes into one scan.
                const auto index = event - WAIT_OBJECT_0;
                if (!FindNextChangeNotification(handles[index]))
                {
                    FindCloseChangeNotification(handles[index]);
                    handles.erase(handles.begin() + index);
                }
                delay = 250;
            }
        }
        for (size_t i = 1; i < handles.size(); ++i)
            FindCloseChangeNotification(handles[i]);
        if (cancel)
            CloseHandle(cancel);
    })
{
}

std::optional<std::vector<Application>> IndexWatcher::takeUpdate()
{
    std::lock_guard lock(mutex);
    return std::exchange(pending, std::nullopt);
}

void IndexWatcher::stop()
{
    worker.request_stop();
    worker.join();
}
