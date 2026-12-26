#pragma once

struct Application;

// Returns true when Windows accepts the request to open the shortcut.
bool launchApplication(const Application& app);
