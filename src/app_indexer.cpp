#include "app_indexer.hpp"

#include <algorithm>
#include <filesystem>
#include <shlobj.h>

namespace fs = std::filesystem;

static void scanPrograms(REFKNOWNFOLDERID folder, std::vector<Application>& apps)
{
    PWSTR directory = nullptr;
    const HRESULT result = SHGetKnownFolderPath(folder, 0, nullptr, &directory);
    if (FAILED(result))
    {
        CoTaskMemFree(directory);
        return;
    }

    const fs::path root(directory);
    CoTaskMemFree(directory);

    std::error_code error;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error);
    for (; it != fs::recursive_directory_iterator(); it.increment(error))
    {
        const auto& path = it->path();
        if (_wcsicmp(path.extension().c_str(), L".lnk") != 0 || !it->is_regular_file(error))
            continue;

        const auto name = path.stem().u8string();
        apps.push_back({std::string(name.begin(), name.end()), path.native()});
    }
}

std::vector<Application> indexApplications()
{
    std::vector<Application> apps;
    scanPrograms(FOLDERID_Programs, apps);
    scanPrograms(FOLDERID_CommonPrograms, apps);
    std::ranges::sort(apps, {}, &Application::name);
    return apps;
}
