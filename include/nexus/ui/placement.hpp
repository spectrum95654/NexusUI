#pragma once
#include <windows.h>
namespace nexus::ui {
inline void center_on_cursor(HWND window) noexcept {
    POINT point{};
    if (!GetCursorPos(&point)) point={0,0};
    MONITORINFO monitor{sizeof(MONITORINFO)};
    RECT bounds{};
    if(!GetMonitorInfoW(MonitorFromPoint(point,MONITOR_DEFAULTTONEAREST),&monitor)
        || !GetWindowRect(window,&bounds)) return;
    auto r=monitor.rcWork;
    int x=r.left+(r.right-r.left-(bounds.right-bounds.left))/2;
    int y=r.top+(r.bottom-r.top-(bounds.bottom-bounds.top))/2;
    SetWindowPos(window,nullptr,x<r.left?r.left:x,y<r.top?r.top:y,0,0,
        SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
}
}
