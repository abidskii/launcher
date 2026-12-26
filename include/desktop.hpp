#pragma once

namespace desktop
{
    bool claimInstance(bool background);
    void attach(void* window);
    void detach();
    bool shouldHide();
    bool hide();
    bool hidden();
    void waitForInput();
}
