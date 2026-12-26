#include "app_indexer.hpp"
#include "app_launcher.hpp"
#include "desktop.hpp"
#include "raylib.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

static std::vector<const Application*> filterApps(
    const std::vector<Application>& applications, std::string_view query)
{
    std::vector<const Application*> matches;
    for (const auto& app : applications)
    {
        const auto found = std::search(app.name.begin(), app.name.end(),
            query.begin(), query.end(), [](unsigned char a, unsigned char b) {
                return std::tolower(a) == std::tolower(b);
            });
        if (query.empty() || found != app.name.end())
            matches.push_back(&app);
    }
    return matches;
}

int main(int argc, char* argv[])
{
    const auto applications = indexApplications();
    if (argc >= 2 && std::string_view(argv[1]) == "--list-apps")
    {
        for (const auto* app : filterApps(applications, argc > 2 ? argv[2] : ""))
            std::cout << app->name << '\n';
        return 0;
    }

    SetConfigFlags(
        FLAG_WINDOW_UNDECORATED |
        FLAG_WINDOW_TOPMOST |
        FLAG_WINDOW_ALWAYS_RUN);

    InitWindow(800, 450, "Launcher");
    if (!IsWindowReady())
        return 1;
    SetExitKey(KEY_NULL);
    desktop::attach(GetWindowHandle());

    SetTargetFPS(60);

    Rectangle searchBar = {20, 20, 760, 50};
    std::string searchQuery;
    auto matches = filterApps(applications, searchQuery);
    constexpr int visibleRows = 8;
    constexpr int rowHeight = 40;
    int firstRow = 0;
    int selectedRow = 0;
    bool launchFailed = false;
    const auto resetResults = [&]() {
        matches = filterApps(applications, searchQuery);
        firstRow = selectedRow = 0;
        launchFailed = false;
    };

    while (!WindowShouldClose())
    {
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
            if (wheel != 0)
            {
                firstRow = std::clamp(firstRow + (wheel < 0 ? 1 : -1), 0, std::max(0, count - visibleRows));
                selectedRow = std::clamp(selectedRow, firstRow, firstRow + visibleRows - 1);
            }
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

        if (count > 0 && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)))
        {
            if (launchApplication(*matches[selectedRow]))
            {
                if (!desktop::hide())
                    break;
                searchQuery.clear();
                resetResults();
                continue;
            }
            launchFailed = true;
        }

        BeginDrawing();

        ClearBackground(Color{24, 19, 33, 255});

        DrawRectangleRounded(
            searchBar,
            0.2f,
            8,
            Color{46, 36, 58, 255});

        const Color primary = {238, 216, 229, 255};
        const Color muted = {179, 161, 193, 255};
        BeginScissorMode(35, 20, 730, 50);
        if (searchQuery.empty())
            DrawText("Search applications...", 35, 35, 20, muted);
        else
            DrawText(searchQuery.c_str(), std::min(35, 765 - MeasureText(searchQuery.c_str(), 20)),
                     35, 20, primary);
        EndScissorMode();

        if (count == 0)
            DrawText(applications.empty() ? "No shortcuts found" : "No matching applications",
                     35, 100, 20, muted);

        BeginScissorMode(20, 82, 760, visibleRows * rowHeight);
        for (int i = firstRow; i < endRow; ++i)
        {
            const int y = 82 + (i - firstRow) * rowHeight;
            if (i == selectedRow)
            {
                DrawRectangleRounded({20, float(y + 1), 760, rowHeight - 2}, 0.35f, 8,
                                     Color{91, 63, 128, 255});
                DrawRectangle(25, y + 9, 3, 22, Color{225, 186, 255, 255});
            }
            DrawText(matches[i]->name.c_str(), 35, y + 10, 20, i == selectedRow ? WHITE : primary);
        }
        EndScissorMode();

        if (count > 0)
            DrawText(TextFormat("%d-%d of %d", firstRow + 1, endRow, count), 35, 415, 16, muted);
        if (launchFailed)
            DrawText("Could not open this shortcut. Check its target or try another.",
                     185, 415, 16, Color{255, 160, 165, 255});
        else if (count > 0)
            DrawText("Arrows or click to select   |   Enter to open", 380, 415, 16, muted);

        EndDrawing();
    }

    desktop::detach();
    CloseWindow();

    return 0;
}
