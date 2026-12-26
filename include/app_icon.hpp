#pragma once

#include <string>
#include <vector>

struct AppIcon
{
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgba;
};

AppIcon readAppIcon(const std::wstring& path);
