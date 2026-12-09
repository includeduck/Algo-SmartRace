#include "WindowCanvas.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

bool WindowCanvas::ClientSize(void* handle, int* width, int* height)
{
    RECT bounds = {};
    if (!GetClientRect(static_cast<HWND>(handle), &bounds))
    {
        return false;
    }
    *width = bounds.right - bounds.left;
    *height = bounds.bottom - bounds.top;
    return *width > 0 && *height > 0;
}

void WindowCanvas::FitToWorkArea(void* handle)
{
    HWND window = static_cast<HWND>(handle);
    MONITORINFO monitor = {};
    monitor.cbSize = sizeof(monitor);
    RECT frame = {};
    if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor) || !GetWindowRect(window, &frame))
    {
        return;
    }
    RECT work = monitor.rcWork;
    int workWidth = work.right - work.left;
    int workHeight = work.bottom - work.top;
    int width = frame.right - frame.left;
    int height = frame.bottom - frame.top;
    bool fits = width <= workWidth && height <= workHeight && frame.left >= work.left && frame.top >= work.top
        && frame.right <= work.right && frame.bottom <= work.bottom;
    if (fits)
    {
        return;
    }
    // Leave a small margin so the window does not look maximised by accident.
    int maxWidth = workWidth * 95 / 100;
    int maxHeight = workHeight * 95 / 100;
    if (width > maxWidth) width = maxWidth;
    if (height > maxHeight) height = maxHeight;
    int x = work.left + (workWidth - width) / 2;
    int y = work.top + (workHeight - height) / 2;
    SetWindowPos(window, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}
