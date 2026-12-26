#pragma once

namespace desktop
{
    void attach(void* window);
    void detach();
    bool shouldHide();
    bool hide();
    bool hidden();
    void waitForInput();
}
