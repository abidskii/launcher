#include "desktop.hpp"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

namespace desktop
{
    namespace
    {
        constexpr UINT trayMessage = WM_APP + 42;
        constexpr int hotkeyId = 1;
        HWND window{};
        NOTIFYICONDATAW icon{};
        UINT taskbarCreated{};
        bool trayReady = false;
        bool hotkeyReady = false;
        bool dismiss = false;
        bool menuOpen = false;

        void show()
        {
            dismiss = false;
            ShowWindow(window, SW_RESTORE);
            SetForegroundWindow(window);
            SetFocus(window);
        }

        void showMenu()
        {
            HMENU menu = CreatePopupMenu();
            if (!menu)
                return;
            AppendMenuW(menu, MF_STRING, 1, L"Show Launcher");
            AppendMenuW(menu, MF_STRING, 2, L"Quit");
            POINT cursor{};
            GetCursorPos(&cursor);
            menuOpen = true;
            SetForegroundWindow(window);
            const int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                                               cursor.x, cursor.y, 0, window, nullptr);
            PostMessageW(window, WM_NULL, 0, 0);
            DestroyMenu(menu);
            menuOpen = false;
            if (command == 1)
                show();
            if (command == 2)
                PostMessageW(window, WM_CLOSE, 0, 0);
        }

        LRESULT CALLBACK handleMessage(HWND hwnd, UINT message, WPARAM key, LPARAM data,
                                       UINT_PTR, DWORD_PTR)
        {
            if (message == WM_HOTKEY && key == hotkeyId)
            {
                if (hidden())
                    show();
                else
                    dismiss = true;
                return 0;
            }
            if (message == trayMessage)
            {
                if (data == WM_LBUTTONUP)
                    show();
                else if (data == WM_RBUTTONUP && !menuOpen)
                    showMenu();
                return 0;
            }
            if (message == WM_ACTIVATE && !menuOpen)
                dismiss = LOWORD(key) == WA_INACTIVE;

            // Explorer recreates the notification area when it restarts.
            if (taskbarCreated && message == taskbarCreated)
            {
                trayReady = Shell_NotifyIconW(NIM_ADD, &icon) != FALSE;
                if (!trayReady && !hotkeyReady)
                    show();
            }
            return DefSubclassProc(hwnd, message, key, data);
        }
    }

    void attach(void* handle)
    {
        window = static_cast<HWND>(handle);
        if (SetWindowSubclass(window, handleMessage, 1, 0))
        {
            taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
            hotkeyReady = RegisterHotKey(window, hotkeyId, MOD_CONTROL | MOD_NOREPEAT, VK_SPACE) != FALSE;
            icon.cbSize = sizeof(icon);
            icon.hWnd = window;
            icon.uID = 1;
            icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
            icon.uCallbackMessage = trayMessage;
            icon.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
            wcscpy_s(icon.szTip, hotkeyReady ? L"Launcher (Ctrl+Space)" : L"Launcher");
            trayReady = Shell_NotifyIconW(NIM_ADD, &icon) != FALSE;
        }
        if (!hotkeyReady || !trayReady)
        {
            const wchar_t* warning = !trayReady && !hotkeyReady
                ? L"Background mode unavailable. Escape will quit Launcher."
                : !hotkeyReady ? L"Ctrl+Space unavailable. Click the Launcher tray icon to reopen."
                               : L"Tray icon unavailable. Use Ctrl+Space to reopen and Alt+F4 to quit.";
            MessageBoxW(window, warning, L"Launcher", MB_OK | MB_ICONWARNING);
            dismiss = false;
        }
    }

    void detach()
    {
        if (hotkeyReady)
            UnregisterHotKey(window, hotkeyId);
        if (trayReady)
            Shell_NotifyIconW(NIM_DELETE, &icon);
        RemoveWindowSubclass(window, handleMessage, 1);
    }

    bool shouldHide()
    {
        return dismiss && (hotkeyReady || trayReady);
    }

    bool hide()
    {
        if (!trayReady && !hotkeyReady)
            return false;
        ShowWindow(window, SW_HIDE);
        dismiss = false;
        return true;
    }

    bool hidden()
    {
        return !IsWindowVisible(window);
    }

    void waitForInput()
    {
        MsgWaitForMultipleObjectsEx(0, nullptr, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
}
