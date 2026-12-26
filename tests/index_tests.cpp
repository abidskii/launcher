#include "index_watcher.hpp"
#include <windows.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <chrono>
#include <iostream>

namespace fs = std::filesystem;
using namespace std::chrono_literals;

static void shortcut(const fs::path& path, const fs::path& target, const wchar_t* args = L"")
{
    Microsoft::WRL::ComPtr<IShellLinkW> link;
    Microsoft::WRL::ComPtr<IPersistFile> file;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)))
        || FAILED(link->SetPath(target.c_str())) || FAILED(link->SetArguments(args))
        || FAILED(link.As(&file)) || FAILED(file->Save(path.c_str(), TRUE)))
        throw std::runtime_error("Shortcut creation failed");
}

static std::vector<Application> nextIndex(IndexWatcher& watcher, size_t count)
{
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (std::chrono::steady_clock::now() < deadline)
    {
        if (auto update = watcher.takeUpdate(); update && update->size() == count)
            return std::move(*update);
        std::this_thread::sleep_for(20ms);
    }
    throw std::runtime_error("Timed out waiting for " + std::to_string(count) + " results");
}

int main(int, char** argv)
{
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return 1;
    const auto root = fs::current_path() / ("index-test-" + std::to_string(GetCurrentProcessId()));
    if (!fs::create_directory(root))
        return 1;
    int status = 0;
    try
    {
        const auto user = root / "user";
        const auto shared = root / "shared";
        const auto target = fs::absolute(argv[0]);
        fs::create_directories(user / "nested");
        fs::create_directory(shared);
        shortcut(user / "nested/App.lnk", target);
        shortcut(shared / "App.lnk", target);
        shortcut(shared / "Missing.lnk", root / "missing.exe");
        IndexWatcher watcher(nullptr, {user, shared}, false);
        const auto initial = nextIndex(watcher, 1);
        if (fs::path(initial[0].path) != user / "nested/App.lnk" || initial[0].duplicatePaths.size() != 1)
            throw std::runtime_error("Expected one merged result, preferring user shortcut");
        shortcut(shared / "App.lnk", target, L"--private");
        nextIndex(watcher, 2);
        shortcut(user / "nested/Another.lnk", target);
        nextIndex(watcher, 3);
        fs::rename(user / "nested/Another.lnk", user / "nested/Renamed.lnk");
        if (nextIndex(watcher, 3).back().name != "Renamed")
            throw std::runtime_error("Rename missing");
        fs::remove(user / "nested/Renamed.lnk");
        nextIndex(watcher, 2);
        watcher.stop();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    fs::remove_all(root);
    CoUninitialize();
    return status;
}
