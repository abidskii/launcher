#include "results.hpp"
#include "app_indexer.hpp"
#include "app_launcher.hpp"
#include "desktop.hpp"
#include "index_watcher.hpp"
#include "search.hpp"
#include "startup.hpp"
#include "usage_history.hpp"
#include "raylib.h"
#include <algorithm>
#include <chrono>
#include <future>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

int main(int argc, char* argv[])
{
    const std::string_view option = argc > 1 ? argv[1] : "";
    if (argc == 2 && (option == "--enable-startup" || option == "--disable-startup"))
        return startup::setEnabled(option == "--enable-startup") ? 0 : 1;

    std::unique_ptr<UsageHistory> history;
    if (startup::localHistoryEnabled())
        history = std::make_unique<UsageHistory>();
    if (option == "--list-apps")
    {
        const auto applications = indexApplications();
        for (const auto* app : filterApps(applications, argc > 2 ? argv[2] : "", history.get()))
            std::cout << app->name << '\n';
        return 0;
    }

    const bool background = argc == 2 && option == "--background";
    if (!desktop::claimInstance(background))
        return 0;

    SetConfigFlags(
        (background ? FLAG_WINDOW_HIDDEN : 0) |
        FLAG_WINDOW_UNDECORATED |
        FLAG_WINDOW_TOPMOST |
        FLAG_WINDOW_ALWAYS_RUN);

    InitWindow(800, 450, "Launcher");
    if (!IsWindowReady())
        return 1;
    SetExitKey(KEY_NULL);
    desktop::attach(GetWindowHandle());

    SetTargetFPS(60);

    IndexWatcher watcher(GetWindowHandle());
    std::vector<Application> applications;
    bool indexing = true;
    IconCache icons;
    const auto clearIcons = [&] {
        for (const auto& [app, texture] : icons)
            if (texture.id)
                UnloadTexture(texture);
        icons.clear();
    };
    std::future<AppIcon> pendingIcon;
    const Application* loading = nullptr;

    Rectangle searchBar = {20, 20, 760, 50};
    std::string searchQuery;
    auto matches = filterApps(applications, searchQuery, history.get());
    int firstRow = 0;
    int selectedRow = 0;
    bool launchFailed = false;
    const auto resetResults = [&]() {
        matches = filterApps(applications, searchQuery, history.get());
        firstRow = selectedRow = 0;
        launchFailed = false;
    };

    while (!WindowShouldClose())
    {
        bool selectionRemoved = false;
        if (auto update = watcher.takeUpdate())
        {
            const auto selection = matches.empty() ? std::wstring{} : matches[selectedRow]->path;
            const int rowOffset = selectedRow - firstRow;
            loading = nullptr; // Discard any pending icon from the previous index.
            clearIcons();
            applications = std::move(*update);
            indexing = false;
            resetResults();
            if (!selection.empty() && !desktop::hidden())
            {
                const auto found = std::ranges::find(matches, selection, &Application::path);
                if (found != matches.end())
                {
                    selectedRow = static_cast<int>(found - matches.begin());
                    const int lastPage = std::max(0, static_cast<int>(matches.size()) - visibleRows);
                    firstRow = std::clamp(selectedRow - rowOffset, 0, lastPage);
                }
                else
                    selectionRemoved = true;
            }
        }

        if (desktop::hidden())
        {
            desktop::waitForInput();
            PollInputEvents();
            continue;
        }

        if (desktop::shouldHide() || IsKeyPressed(KEY_ESCAPE))
        {
            if (!desktop::hide())
                break;
            searchQuery.clear();
            resetResults();
            continue;
        }

        const int previousRow = selectedRow;
        const auto previousQuery = searchQuery;
        int character = GetCharPressed();

        while (character > 0)
        {

            if (character >= 32 && character <= 126)
            {
                searchQuery.push_back(
                    static_cast<char>(character));
            }

            character = GetCharPressed();
        }

        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) &&
            !searchQuery.empty())
        {
            searchQuery.pop_back();
        }

        if (searchQuery != previousQuery)
            resetResults();

        const int count = static_cast<int>(matches.size());
        const float wheel = GetMouseWheelMove();
        if (count > 0)
        {
            scrollResults(wheel, count, firstRow, selectedRow);
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN))
                selectedRow = std::min(selectedRow + 1, count - 1);
            if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP))
                selectedRow = std::max(selectedRow - 1, 0);

            firstRow = std::clamp(firstRow, selectedRow - visibleRows + 1, selectedRow);
        }
        const int endRow = std::min(firstRow + visibleRows, count);
        const Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && mouse.x >= 20 && mouse.x < 780 &&
            mouse.y >= 82 && mouse.y < 82 + (endRow - firstRow) * rowHeight)
            selectedRow = firstRow + static_cast<int>(mouse.y - 82) / rowHeight;

        if (selectedRow != previousRow)
            launchFailed = false;

        if (!selectionRemoved && count > 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)))
        {
            if (launchApplication(*matches[selectedRow]))
            {
                if (history && !history->recordLaunch(matches[selectedRow]->path))
                    TraceLog(LOG_WARNING, "Could not save launch history");
                if (!desktop::hide())
                    break;
                searchQuery.clear();
                resetResults();
                continue;
            }
            launchFailed = true;
        }

        // Keep shell calls off the UI thread and GPU operations on it.
        if (pendingIcon.valid() && pendingIcon.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
        {
            AppIcon icon = pendingIcon.get();
            if (loading)
                icons.emplace(loading, uploadIcon(icon));
            loading = nullptr;
        }
        for (int i = firstRow; !pendingIcon.valid() && i < endRow; ++i)
        {
            if (!icons.contains(matches[i]))
            {
                loading = matches[i];
                pendingIcon = std::async(std::launch::async, readAppIcon, loading->path);
            }
        }

        BeginDrawing();

        ClearBackground(Color{24, 19, 33, 255});

        DrawRectangleRounded(
            searchBar,
            0.2f,
            8,
            Color{46, 36, 58, 255});

        BeginScissorMode(35, 20, 730, 50);
        if (searchQuery.empty())
            DrawText("Search applications...", 35, 35, 20, muted);
        else
            DrawText(searchQuery.c_str(), std::min(35, 765 - MeasureText(searchQuery.c_str(), 20)),
                     35, 20, primary);
        EndScissorMode();

        if (indexing)
            DrawText("Finding applications...", 35, 100, 20, muted);
        else if (count == 0)
            DrawText(applications.empty() ? "No applications found" : "No matching applications",
                     35, 100, 20, muted);

        drawResults(matches, icons, firstRow, endRow, selectedRow);

        if (count > 0)
            DrawText(TextFormat("%d-%d of %d", firstRow + 1, endRow, count), 35, 415, 16, muted);
        if (launchFailed)
            DrawText("Could not open this application. Try another result.",
                     185, 415, 16, Color{255, 160, 165, 255});
        else if (count > 0)
            DrawText("Arrows or click to select   |   Enter to open", 380, 415, 16, muted);

        // EndDrawing swaps buffers before waiting. Poll while an icon is still loading.
        if (!pendingIcon.valid())
            EnableEventWaiting();
        EndDrawing();
        DisableEventWaiting();
    }

    watcher.stop();
    clearIcons();
    desktop::detach();
    CloseWindow();

    return 0;
}
