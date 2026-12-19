#pragma once
#include "Core.h"
enum class Kind { Window, Icon, Taskbar, Floor };
struct Roof {
    Key key;
    Kind kind;
    float x, y, w;
    vector<pair<float, float>> spans; // exposed spans, relative to x
    bool visible(float px) const {
        for (auto [a, b] : spans)
            if (px >= x + a && px < x + b)
                return true;
        return false;
    }
};
struct Monitor {
    HMONITOR handle{};
    RECT bounds{}, work{};
    float scale = 1, w = 0, h = 0;
    P local(POINT p) const { return {(p.x - bounds.left) / scale, (p.y - bounds.top) / scale}; }
    float floor() const { return work.bottom < bounds.bottom - 3 ? (work.bottom - bounds.top) / scale : h; }
};
vector<Monitor> monitors() {
    vector<Monitor> list;
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR h, HDC, LPRECT, LPARAM p) -> BOOL {
            MONITORINFO m{sizeof m};
            GetMonitorInfo(h, &m);
            UINT x = 96, y = 96;
            GetDpiForMonitor(h, MDT_EFFECTIVE_DPI, &x, &y);
            float s = x / 96.f;
            ((vector<Monitor>*)p)
                ->push_back({h, m.rcMonitor, m.rcWork, s, (m.rcMonitor.right - m.rcMonitor.left) / s,
                             (m.rcMonitor.bottom - m.rcMonitor.top) / s});
            return TRUE;
        },
        (LPARAM)&list);
    return list;
}
constexpr Key Ground = 1, Bar = 2;
struct WindowTracker {
    struct Window {
        Key key;
        RECT r;
    };
    vector<Window> windows, icons;
    HWND panel{};
    bool fullscreen = false;
    static inline atomic_bool dirty = true;
    HWINEVENTHOOK hook{};
    void start(HWND panelWindow) {
        panel = panelWindow;
        hook = SetWinEventHook(
            EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr,
            [](HWINEVENTHOOK, DWORD, HWND, long obj, long, DWORD, DWORD) {
                if (obj == OBJID_WINDOW)
                    dirty = true;
            },
            0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    }
    ~WindowTracker() {
        if (hook)
            UnhookWinEvent(hook);
    }
    void capture() {
        windows.clear();
        dirty = false;
        fullscreen = false;
        EnumWindows(
            [](HWND h, LPARAM lp) -> BOOL {
                auto& o = *(WindowTracker*)lp;
                if (!IsWindowVisible(h) || IsIconic(h))
                    return TRUE;
                DWORD pid;
                GetWindowThreadProcessId(h, &pid);
                if (pid == GetCurrentProcessId() && h != o.panel)
                    return TRUE;
                wchar_t name[150]{};
                GetClassName(h, name, 150);
                wstring_view c(name);
                if (c == L"Progman" || c == L"WorkerW" || c == L"Shell_TrayWnd" ||
                    c == L"Shell_SecondaryTrayWnd" || c == L"tooltips_class32" || c == L"SysShadow" ||
                    c == L"#32768" || c == L"Windows.UI.Core.CoreWindow" ||
                    c == L"XamlExplorerHostIslandWindow" || c == L"ApplicationManager_DesktopShellWindow")
                    return TRUE;
                DWORD cloak = 0;
                DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloak, sizeof cloak);
                if (cloak || (GetWindowLongPtr(h, GWL_EXSTYLE) & WS_EX_TRANSPARENT))
                    return TRUE;
                RECT r{};
                // This popup has no invisible resize borders. DWM's copy can lag a
                // compositor frame behind WM_MOVE during a live caption drag.
                if (h == o.panel ||
                    FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r)))
                    GetWindowRect(h, &r);
                if (r.right - r.left < 56 || r.bottom - r.top < 24)
                    return TRUE;
                if (h == GetForegroundWindow() && h != o.panel) {
                    MONITORINFO m{sizeof m};
                    GetMonitorInfo(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &m);
                    RECT b = m.rcMonitor;
                    if (r.top <= b.top && r.left <= b.left && r.right >= b.right && r.bottom >= b.bottom &&
                        !(GetWindowLongPtr(h, GWL_STYLE) & WS_CAPTION))
                        o.fullscreen = true;
                }
                o.windows.push_back({Key(h), r});
                return TRUE;
            },
            (LPARAM)this);
    }
    // Query Explorer's desktop view through Shell COM. No remote process memory access.
    void desktop() {
        icons.clear();
        ComPtr<IShellWindows> shell;
        if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&shell))))
            return;
        VARIANT loc{}, root{};
        loc.vt = VT_I4;
        loc.lVal = CSIDL_DESKTOP;
        long handle{};
        ComPtr<IDispatch> disp;
        if (shell->FindWindowSW(&loc, &root, SWC_DESKTOP, &handle, SWFO_NEEDDISPATCH, &disp) != S_OK)
            return;
        ComPtr<IServiceProvider> provider;
        ComPtr<IShellBrowser> browser;
        ComPtr<IShellView> view;
        ComPtr<IFolderView2> folder;
        if (FAILED(disp.As(&provider)) ||
            FAILED(provider->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(&browser))) ||
            FAILED(browser->QueryActiveShellView(&view)) || FAILED(view.As(&folder)))
            return;
        HWND hwnd{};
        view->GetWindow(&hwnd);
        if (!hwnd || !IsWindowVisible(hwnd))
            return;
        auto list = FindWindowEx(hwnd, nullptr, L"SysListView32", nullptr);
        if (list && !IsWindowVisible(list))
            return;
        int n = 0, size = 48;
        FOLDERVIEWMODE mode;
        folder->GetViewModeAndIconSize(&mode, &size);
        POINT grid{size + 30, 0};
        folder->GetSpacing(&grid);
        folder->ItemCount(SVGIO_ALLVIEW, &n);
        for (int i = 0; i < min(n, 512); i++) {
            PITEMID_CHILD item = nullptr;
            if (FAILED(folder->Item(i, &item)) || !item)
                continue;
            POINT p{};
            if (SUCCEEDED(folder->GetItemPosition(item, &p))) {
                ClientToScreen(list ? list : hwnd, &p);
                p.x += (grid.x - size) / 2;
                p.y += 3;
                icons.push_back({Key(0x100000000ULL + i), {p.x, p.y, p.x + size, p.y + size}});
            }
            CoTaskMemFree(item);
        }
    }
    vector<Roof> project(const Monitor& m) {
        vector<Roof> out;
        vector<RECT> above;
        auto add = [&](Window item, Kind k) {
            RECT r = item.r, tmp;
            if (!IntersectRect(&tmp, &r, &m.bounds) || r.top < m.bounds.top - 12 || r.top >= m.work.bottom)
                return;
            float s = m.scale, x = (r.left - m.bounds.left) / s, y = max(3.f, (r.top - m.bounds.top) / s),
                  w = (r.right - r.left) / s;
            if (w > 32000)
                return;
            Roof a{item.key, k, x, y, w, {{max(0.f, -x), min(w, m.w - x)}}};
            for (auto& c : above) {
                if (c.bottom <= r.top - 2 || c.top > r.top + 1)
                    continue;
                float l = (c.left - r.left) / s, b = (c.right - r.left) / s;
                vector<pair<float, float>> rest;
                for (auto [u, v] : a.spans) {
                    if (l > u)
                        rest.emplace_back(u, min(v, l));
                    if (b < v)
                        rest.emplace_back(max(u, b), v);
                }
                a.spans.swap(rest);
                if (a.spans.empty())
                    break;
            }
            out.push_back(move(a));
        };
        for (auto& win : windows) {
            add(win, Kind::Window);
            above.push_back(win.r);
        }
        for (auto& ic : icons)
            add(ic, Kind::Icon);
        if (m.floor() < m.h)
            out.push_back({Bar, Kind::Taskbar, 0, m.floor(), m.w, {{0.f, m.w}}});
        out.push_back({Ground, Kind::Floor, 0, m.h, m.w, {{0.f, m.w}}});
        return out;
    }
};
