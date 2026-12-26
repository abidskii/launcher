#include "app_launcher.hpp"
#include "app_indexer.hpp"

#include <windows.h>
#include <shellapi.h>

bool launchApplication(const Application& app)
{
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(init) && init != RPC_E_CHANGED_MODE)
        return false;

    // Wait for the shell to finish dispatching before the launcher exits.
    SHELLEXECUTEINFOW request{};
    request.cbSize = sizeof(request);
    request.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    request.lpVerb = L"open";
    request.lpFile = app.path.c_str();
    request.nShow = SW_SHOWNORMAL;
    const bool opened = ShellExecuteExW(&request) != FALSE;

    if (SUCCEEDED(init))
        CoUninitialize();
    return opened;
}
