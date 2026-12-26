#pragma once

struct Resources
{
    double residentMiB;
    double privateMiB;
    unsigned long handles;
};

Resources resources();
void prepareWindow(void* handle);
bool cycleWindow(void* handle);
