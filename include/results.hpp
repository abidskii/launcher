#pragma once

#include "app_icon.hpp"
#include "app_indexer.hpp"
#include "raylib.h"
#include <algorithm>
#include <unordered_map>

using IconCache = std::unordered_map<const Application*, Texture2D>;
inline constexpr int visibleRows = 8;
inline constexpr int rowHeight = 40;
inline constexpr Color primary = {238, 216, 229, 255};
inline constexpr Color muted = {179, 161, 193, 255};

inline void scrollResults(float wheel, int count, int& firstRow, int& selectedRow)
{
    if (!wheel || !count)
        return;
    firstRow = std::clamp(firstRow + (wheel < 0 ? 1 : -1), 0, std::max(0, count - visibleRows));
    selectedRow = std::clamp(selectedRow, firstRow, firstRow + visibleRows - 1);
}

inline Texture2D uploadIcon(AppIcon& icon)
{
    Texture2D texture{};
    if (!icon.rgba.empty())
    {
        texture = LoadTextureFromImage({icon.rgba.data(), icon.width, icon.height, 1,
                                        PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
        if (texture.id)
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    return texture;
}

inline void drawResults(const std::vector<const Application*>& matches, const IconCache& icons,
                        int firstRow, int endRow, int selectedRow)
{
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
        const auto icon = icons.find(matches[i]);
        if (icon != icons.end() && icon->second.id)
            DrawTextureEx(icon->second, {36, float(y + 7)}, 0, 26.0f / icon->second.width, WHITE);
        else
            DrawRectangleRounded({39, float(y + 10), 20, 20}, 0.35f, 6, muted);
        DrawText(matches[i]->name.c_str(), 75, y + 10, 20, i == selectedRow ? WHITE : primary);
    }
    EndScissorMode();
}
