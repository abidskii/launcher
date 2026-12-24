#pragma once

#include <string>
#include <vector>

struct Application
{
    std::string name; // UTF-8 for Raylib
    std::wstring path;
};

std::vector<Application> indexApplications();
