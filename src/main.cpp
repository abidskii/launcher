#include "app_indexer.hpp"
#include "raylib.h"
#include <iostream>
#include <string_view>
#include <string>

int main(int argc, char* argv[])
{
    const auto applications = indexApplications();
    if (argc == 2 && std::string_view(argv[1]) == "--list-apps")
    {
        for (const auto& app : applications)
            std::cout << app.name << '\n';
        return 0;
    }

    SetConfigFlags(
        FLAG_WINDOW_UNDECORATED |
        FLAG_WINDOW_TOPMOST);

    InitWindow(800, 450, "Launcher");

    SetTargetFPS(60);

    Rectangle searchBar = {20, 20, 760, 50};
    std::string searchQuery;

    while (!WindowShouldClose())
    {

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

        if (IsKeyPressed(KEY_BACKSPACE) &&
            !searchQuery.empty())
        {
            searchQuery.pop_back();
        }

        BeginDrawing();

        ClearBackground(Color{24, 19, 33, 255});

        DrawRectangleRounded(
            searchBar,
            0.2f,
            8,
            Color{28, 22, 33, 255});

        DrawText(
            searchQuery.c_str(),
            searchBar.x + 15,
            searchBar.y + 15,
            20,
            Color{238, 216, 229, 255});

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
