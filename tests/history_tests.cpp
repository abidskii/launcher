#include "search.hpp"
#include "usage_history.hpp"
#include <chrono>
#include <fstream>
#include <iostream>

int main()
{
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path file = "test-usage-" + std::to_string(id) + ".tsv";
    const std::vector<Application> apps{
        {"Task", L"Task.lnk"}, {"Task Manager", L"Manager.lnk"},
        {"Task Scheduler", L"C:\\My Apps\\\u00e9.lnk"}, {"Task Scheduler", L"Other.lnk"}
    };
    int failures = 0;
    const auto check = [&](bool passed, const char* label) {
        if (!passed)
        {
            std::cerr << label << '\n';
            ++failures;
        }
    };
    {
        std::ofstream fixture(file);
        fixture << "bad row\n1\t200\tTask.lnk\n1\t300\tManager.lnk\n";
    }
    {
        UsageHistory history(file);
        check(filterApps(apps, "", &history).front() == &apps[1], "Recency breaks count ties");
        check(history.recordLaunch(apps[2].path), "First save");
        check(history.recordLaunch(apps[2].path), "Second save");
    }
    const UsageHistory restored(file);
    const auto usage = restored.lookup(apps[2].path);
    check(usage.count == 2 && usage.lastLaunchMs > 300, "Restored Unicode path and timestamp");
    check(restored.lookup(apps[3].path).count == 0, "Separate shortcuts with identical names");
    check(restored.lookup(apps[1].path).count == 1, "Preserved older launches");
    check(filterApps(apps, "", &restored).front() == &apps[2], "Frequency for empty query");
    check(filterApps(apps, "tas", &restored).front() == &apps[2], "Frequency for matching prefixes");
    check(filterApps(apps, "task", &restored).front() == &apps[0], "Exact match always wins");
    check(filterApps(apps, "manager", &restored).size() == 1, "History cannot add nonmatches");
    auto merged = apps;
    merged[3].duplicatePaths.push_back(merged[2].path);
    merged.erase(merged.begin() + 2);
    check(filterApps(merged, "", &restored).front() == &merged.back(), "Merged shortcut retains usage");
    UsageHistory unavailable(file / "invalid.tsv");
    check(!unavailable.recordLaunch(apps[1].path) && unavailable.lookup(apps[1].path).count == 1,
          "Unavailable storage keeps session ranking");
    std::filesystem::remove(file);
    return failures ? 1 : 0;
}
