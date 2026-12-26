#include "startup.hpp"
#include <windows.h>
#include <string>

namespace startup
{
    namespace
    {
        constexpr wchar_t runKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
        constexpr wchar_t valueName[] = L"abidskii.Launcher";

        std::wstring startupCommand()
        {
            wchar_t path[MAX_PATH]{};
            const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
            if (!length || length >= MAX_PATH)
                return {};
            return L"\"" + std::wstring(path) + L"\" --background";
        }
    }

    bool localHistoryEnabled()
    {
#ifdef LAUNCHER_PACKAGE
        DWORD value = 0;
        DWORD size = sizeof(value);
        return RegGetValueW(HKEY_CURRENT_USER, L"Software\\abidskii\\Launcher",
                            L"LocalHistory", RRF_RT_REG_DWORD, nullptr, &value, &size)
                   == ERROR_SUCCESS && value == 1;
#else
        return true;
#endif
    }

    bool enabled()
    {
        wchar_t value[MAX_PATH + 1]{};
        DWORD size = sizeof(value);
        const auto command = startupCommand();
        return !command.empty() &&
               RegGetValueW(HKEY_CURRENT_USER, runKey, valueName, RRF_RT_REG_SZ,
                            nullptr, value, &size) == ERROR_SUCCESS && command == value;
    }

    bool setEnabled(bool enable)
    {
        if (!enable)
        {
            if (!enabled())
                return true;
            const auto result = RegDeleteKeyValueW(HKEY_CURRENT_USER, runKey, valueName);
            return result == ERROR_SUCCESS || result == ERROR_FILE_NOT_FOUND;
        }
        const auto command = startupCommand();
        if (command.empty() || command.size() >= MAX_PATH)
            return false;
        const auto bytes = static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t));
        return RegSetKeyValueW(HKEY_CURRENT_USER, runKey, valueName, REG_SZ,
                               command.c_str(), bytes) == ERROR_SUCCESS;
    }
}
