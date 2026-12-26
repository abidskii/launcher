#include "app_launcher.hpp"
#include "app_indexer.hpp"

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>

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
    request.nShow = SW_SHOWNORMAL;
    PIDLIST_ABSOLUTE item = nullptr;
    const bool packaged = app.path.starts_with(appsFolderPrefix);
    if (packaged)
    {
        SHParseDisplayName(app.path.c_str(), nullptr, &item, 0, nullptr);
        request.fMask |= SEE_MASK_IDLIST;
        request.lpIDList = item;
    }
    else
        request.lpFile = app.path.c_str();
    const bool opened = (!packaged || item) && ShellExecuteExW(&request) != FALSE;
    CoTaskMemFree(item);

    if (SUCCEEDED(init))
        CoUninitialize();
    return opened;
}
