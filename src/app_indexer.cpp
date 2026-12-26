#include "app_indexer.hpp"

#include <algorithm>
#include <filesystem>
#include <shlobj.h>
#include <wrl/client.h>
#include <map>
#include <tuple>

namespace fs = std::filesystem;

ProgramFolders programFolders()
{
    ProgramFolders roots;
    for (const auto* folder : {&FOLDERID_Programs, &FOLDERID_CommonPrograms})
    {
        PWSTR directory = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(*folder, 0, nullptr, &directory)))
            roots.emplace_back(directory);
        CoTaskMemFree(directory);
    }
    return roots;
}

// Include the display name and launch settings so distinct profiles and tools survive.
using ShortcutKey = std::tuple<std::wstring, std::wstring, std::wstring, std::wstring, DWORD, int>;
using Seen = std::map<ShortcutKey, size_t>;

static bool includeShortcut(const fs::path& path, Seen& seen, std::vector<Application>& apps)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> file;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)))
        || FAILED(link.As(&file)))
        return true;
    const HRESULT loaded = file->Load(path.c_str(), STGM_READ);
    if (FAILED(loaded))
        return loaded != STG_E_INVALIDHEADER && loaded != STG_E_FILENOTFOUND;

    // Never resolve links interactively or probe remote/removable drives.
    std::wstring buffer(32768, L'\0');
    if (link->GetPath(buffer.data(), static_cast<int>(buffer.size()), nullptr, 0) != S_OK || !buffer[0])
        return true;
    const fs::path target(buffer.c_str());
    if (target.is_absolute() && target.native()[1] == L':' &&
        GetDriveTypeW(target.root_path().c_str()) == DRIVE_FIXED &&
        GetFileAttributesW(target.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        const auto error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
            return false;
    }

    if (FAILED(link->GetArguments(buffer.data(), static_cast<int>(buffer.size()))))
        return true;
    std::wstring arguments(buffer.c_str());
    ComPtr<IShellLinkDataList> data;
    DWORD flags{};
    int show{};
    if (FAILED(link->GetWorkingDirectory(buffer.data(), static_cast<int>(buffer.size())))
        || FAILED(link->GetShowCmd(&show)) || FAILED(link.As(&data)) || FAILED(data->GetFlags(&flags)))
        return true;
    ShortcutKey key{path.stem().native(), target.native(), arguments, buffer.c_str(),
                    flags & SLDF_RUNAS_USER, show};
    auto [entry, inserted] = seen.emplace(std::move(key), apps.size());
    if (!inserted)
        apps[entry->second].duplicatePaths.push_back(path.native());
    return inserted;
}

static void scanPrograms(const fs::path& root, Seen& seen, std::vector<Application>& apps)
{
    std::error_code error;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error);
    for (; it != fs::recursive_directory_iterator(); it.increment(error))
    {
        const auto& path = it->path();
        if (_wcsicmp(path.extension().c_str(), L".lnk") != 0 || !it->is_regular_file(error))
            continue;
        if (!includeShortcut(path, seen, apps))
            continue;

        const auto name = path.stem().u8string();
        apps.push_back({std::string(name.begin(), name.end()), path.native()});
    }
}

std::vector<Application> indexApplications(const ProgramFolders& folders)
{
    std::vector<Application> apps;
    Seen seen;
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    for (const auto& root : folders)
        scanPrograms(root, seen, apps);
    if (SUCCEEDED(init))
        CoUninitialize();
    std::ranges::sort(apps, {}, &Application::name);
    return apps;
}
