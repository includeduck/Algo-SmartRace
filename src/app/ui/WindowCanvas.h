#pragma once

namespace WindowCanvas
{
    bool ClientSize(void* handle, int* width, int* height);
    // Shrinks the window (frame and title bar included) to fit the work area
    // of its monitor and centres it there, so the caption buttons stay on screen.
    void FitToWorkArea(void* handle);
}
