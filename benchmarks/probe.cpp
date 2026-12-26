#include "probe.hpp"
#include <windows.h>
#include <psapi.h>
#include <stdexcept>

Resources resources()
{
    PROCESS_MEMORY_COUNTERS_EX memory{};
    DWORD handles{};
    HANDLE process = GetCurrentProcess();
    if (!GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory))
        || !GetProcessHandleCount(process, &handles))
        throw std::runtime_error("Resource counters unavailable");
    constexpr double mib = 1024 * 1024;
    return {memory.WorkingSetSize / mib, memory.PrivateUsage / mib, handles};
}

void prepareWindow(void* handle)
{
    HWND window = static_cast<HWND>(handle);
    const auto style = GetWindowLongPtrW(window, GWL_EXSTYLE);
    SetWindowLongPtrW(window, GWL_EXSTYLE, (style & ~WS_EX_APPWINDOW) | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
    if (!SetWindowPos(window, nullptr, GetSystemMetrics(SM_XVIRTUALSCREEN) - 1000, 0, 0, 0,
                      SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE | SWP_FRAMECHANGED))
        throw std::runtime_error("Cannot position benchmark window");
}

bool cycleWindow(void* handle)
{
    HWND window = static_cast<HWND>(handle);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    const bool visible = IsWindowVisible(window);
    ShowWindow(window, SW_HIDE);
    return visible && !IsWindowVisible(window);
}
