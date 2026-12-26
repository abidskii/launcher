#include "probe.hpp"
#include "results.hpp"
#include "search.hpp"
#include "usage_history.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <iterator>

using Clock = std::chrono::steady_clock;

static double elapsedMs(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

static void sample(const char* stage, int cycles, Clock::time_point start)
{
    const auto usage = resources();
    std::cout << stage << ',' << cycles << ',' << elapsedMs(start) << ',' << usage.residentMiB
              << ',' << usage.privateMiB << ',' << usage.handles << '\n';
}

int main()
{
    const auto start = Clock::now();
    std::cout << std::fixed << std::setprecision(3)
              << "stage,iterations,elapsed_ms,resident_mib,private_mib,handles\n";
    sample("initial", 0, start);
    const auto apps = indexApplications();
    const UsageHistory history;
    sample("indexed", static_cast<int>(apps.size()), start);
    if (apps.empty())
        return 1;

    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(800, 450, "Launcher benchmark");
    if (!IsWindowReady())
        return 1;
    prepareWindow(GetWindowHandle());
    sample("window", 1, start);
    auto matches = filterApps(apps, "", &history);
    IconCache icons;
    const int count = static_cast<int>(matches.size());
    int first = 0, selected = 0;
    const auto draw = [&] {
        BeginDrawing();
        ClearBackground(BLACK);
        drawResults(matches, icons, first, std::min(first + visibleRows, count), selected);
        EndDrawing();
    };
    draw();
    sample("first_frame", 1, start);

    const char* queries[] = {"", "a", "chr", "gchr", "cmd", "vsc", "tsk", "notfound999", "win", "fi"};
    const auto searchStart = Clock::now();
    for (int i = 0; i < 10000; ++i)
    {
        auto results = filterApps(apps, queries[i % std::size(queries)], &history);
        if (results.size() > apps.size())
            return 2;
    }
    sample("search", 10000, searchStart);

    const auto iconStart = Clock::now();
    int uploaded = 0;
    for (const auto& app : apps)
    {
        auto image = readAppIcon(app.path);
        icons[&app] = uploadIcon(image);
        if (icons[&app].id)
            ++uploaded;
        if (icons.size() == visibleRows)
            sample("first_icons", visibleRows, iconStart);
    }
    sample("uploaded_icons", uploaded, iconStart);
    const auto scrollStart = Clock::now();
    const int last = std::max(0, count - visibleRows);
    int direction = -1;
    for (int i = 1; i <= 1000; ++i)
    {
        scrollResults(static_cast<float>(direction), count, first, selected);
        if (first < 0 || first > last || selected < first || selected >= std::min(count, first + visibleRows))
            return 3;
        if (first == last || first == 0)
            direction = -direction;
        draw();
        if (i % 100 == 0)
            sample("scroll", i, scrollStart);
    }

    const auto toggleStart = Clock::now();
    for (int i = 1; i <= 1000; ++i)
    {
        if (!cycleWindow(GetWindowHandle()))
            return 4;
        PollInputEvents();
        if (i % 100 == 0)
            sample("show_hide", i, toggleStart);
    }
    for (const auto& [app, texture] : icons)
        if (texture.id)
            UnloadTexture(texture);
    CloseWindow();
    sample("closed", 1, start);
}
