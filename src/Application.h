#pragma once
#include "Accessibility.h"
constexpr UINT TrayMsg = WM_APP + 10, Reveal = WM_APP + 11;
constexpr wchar_t MainClass[] = L"CozyWindows.Tray.1";
constexpr wchar_t PaintClass[] = L"CozyWindows.Overlay.1";
constexpr wchar_t InputClass[] = L"CozyWindows.Hit.1";
constexpr wchar_t AppName[] = L"CozyWindows";
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK HitProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK Editor(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR);
inline bool heldKey(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}
struct Overlay {
    Monitor monitor;
    CharacterSystem s;
    Surface paint;
    HWND output{}, hit{};
    bool shown = false;
    vector<RECT> regions;
    Overlay(Monitor m) : monitor(m), s(m) {
        auto r = m.bounds;
        int w = r.right - r.left, h = r.bottom - r.top;
        DWORD opts = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED;
        output =
            CreateWindowEx(opts | WS_EX_TRANSPARENT | WS_EX_NOREDIRECTIONBITMAP, PaintClass, L"", WS_POPUP,
                           r.left, r.top, w, h, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
        hit = CreateWindowEx(opts, InputClass, L"", WS_POPUP, r.left, r.top, w, h, nullptr, nullptr,
                             GetModuleHandle(nullptr), nullptr);
        if (!output || !hit)
            throw runtime_error("Unable to create overlay");
        SetWindowLongPtr(hit, GWLP_USERDATA, (LONG_PTR)this);
        SetLayeredWindowAttributes(output, 0, 255, LWA_ALPHA);
        SetLayeredWindowAttributes(hit, 0, 1, LWA_ALPHA);
        paint.create(output, w, h, 96 * m.scale);
    }
    void capturePolicy() {
        if (!SetWindowDisplayAffinity(output, cfg.capture ? 0x11 : WDA_NONE) && cfg.capture)
            SetWindowDisplayAffinity(output, WDA_MONITOR);
    }
    void hide() {
        if (!shown)
            return;
        ShowWindow(output, SW_HIDE);
        ShowWindow(hit, SW_HIDE);
        shown = false;
        regions.clear();
        if (GetCapture() == hit)
            ReleaseCapture();
        s.dig = s.holding = false;
    }
    void updateInput(bool alt) {
        vector<RECT> next;
        float k = monitor.scale;
        for (auto r : s.targets(alt)) {
            RECT area{LONG(floorf(r.left * k)), LONG(floorf(r.top * k)), LONG(ceilf(r.right * k)),
                      LONG(ceilf(r.bottom * k))};
            if (area.right > area.left && area.bottom > area.top)
                next.push_back(area);
        }
        if (next.size() == regions.size() &&
            (next.empty() || memcmp(next.data(), regions.data(), next.size() * sizeof(RECT)) == 0))
            return;
        regions.swap(next);
        if (regions.empty()) {
            ShowWindow(hit, SW_HIDE);
            return;
        }
        HRGN total = CreateRectRgn(0, 0, 0, 0);
        for (auto& a : regions) {
            HRGN one = CreateRectRgnIndirect(&a);
            CombineRgn(total, total, one, RGN_OR);
            DeleteObject(one);
        }
        if (!SetWindowRgn(hit, total, TRUE))
            DeleteObject(total);
        if (!IsWindowVisible(hit))
            ShowWindow(hit, SW_SHOWNOACTIVATE);
    }
    void frame(float dt, float idle, POINT pos, bool shift, bool alt, bool top, bool probe) {
        P p = monitor.local(pos);
        s.pointer(p, dt, shift);
        s.tick(dt, idle, p, {p.x - s.last.x, p.y - s.last.y}, shift);
        if (!probe)
            s.overnight(idle);
        s.characters(dt);
        paint.begin();
        s.draw(paint);
        if (probe)
            paint.rect({4, 4, 13, 13}, 0x33eeb7);
        paint.present();
        if (!shown) {
            ShowWindow(output, SW_SHOWNOACTIVATE);
            shown = true;
        }
        if (top)
            SetWindowPos(output, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        updateInput(alt);
    }
    ~Overlay() {
        DestroyWindow(hit);
        DestroyWindow(output);
    }
};
LRESULT CALLBACK HitProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto o = (Overlay*)GetWindowLongPtr(h, GWLP_USERDATA);
    if (!o)
        return DefWindowProc(h, msg, wp, lp);
    auto& s = o->s;
    P p = {GET_X_LPARAM(lp) / o->monitor.scale, GET_Y_LPARAM(lp) / o->monitor.scale};
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETCURSOR:
        SetCursor(LoadCursor(nullptr, s.write || s.ice.active() ? IDC_CROSS
                                      : heldKey(VK_MENU)        ? IDC_SIZEALL
                                                                : IDC_HAND));
        return TRUE;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        s.down(p, heldKey(VK_MENU), msg == WM_LBUTTONDBLCLK);
        if (s.holding || s.dig)
            SetCapture(h);
        return 0;
    case WM_LBUTTONUP:
        s.up(p);
        if (GetCapture() == h)
            ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        s.dig = false;
        s.holding = false;
        return 0;
    }
    return DefWindowProc(h, msg, wp, lp);
}
class Application {
    DWORD lastFrame = 0;
    ULONGLONG nextWindows = 0, nextIcons = 0, nextCheck = 0, topTime = 0, nextUI = 0, startTime = 0;
    int night = -1;
    bool dnd = false, saving = false, reduce = false, blocked = false, esc = false;
    bool focusAvailable = false;
    winrt::Windows::UI::Shell::FocusSessionManager focus{nullptr};

public:
    bool smoke = false, idleTest = false, recreate = false, done = false;
    bool movingPanel = false, inFrame = false;
    static constexpr UINT_PTR MoveTimer = 71;
    int frames = 0, probes = 0, through = 0;
    HWND main{};
    TrayUI ui;
    WindowTracker tracker;
    NOTIFYICONDATA icon{sizeof icon};
    UINT taskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
    vector<unique_ptr<Overlay>> screens;
    void notify() {
        icon.hWnd = main;
        icon.uID = 1;
        icon.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
        icon.uCallbackMessage = TrayMsg;
        icon.hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(1));
        wcscpy_s(icon.szTip, L"CozyWindows  ·  Winter Toys & weather");
        if (!smoke)
            Shell_NotifyIcon(NIM_ADD, &icon);
    }
    CharacterSystem& current() {
        POINT p{};
        GetCursorPos(&p);
        HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
        for (auto& o : screens)
            if (m == o->monitor.handle)
                return o->s;
        return screens.front()->s;
    }
    void save() {
        if (!smoke)
            cfg.save();
    }
    void hotkeys() {
        UnregisterHotKey(main, 1);
        UnregisterHotKey(main, 2);
        if (!cfg.allowKeys || smoke)
            return;
        UINT flags = MOD_CONTROL | MOD_ALT | MOD_NOREPEAT;
        bool a = RegisterHotKey(main, 1, flags, cfg.hotkey) != 0,
             b = RegisterHotKey(main, 2, flags, 'P') != 0;
        if (!a || !b)
            ui.toast(L"A shortcut is already taken. Choose a different key in Settings.");
    }
    void refresh() {
        ui.scene = nullptr;
        screens.clear();
        for (auto m : monitors()) {
            auto& o = screens.emplace_back(make_unique<Overlay>(m));
            o->capturePolicy();
        }
        if (screens.empty())
            throw runtime_error("No desktop display detected");
        ui.scene = &current();
        nextIcons = nextWindows = 0;
        recreate = false;
        wallpapers.enumerate();
    }
    void show(bool compact, int page = Home, bool activate = true) {
        ui.scene = &current();
        ui.show(compact, page, activate);
    }
    void choose(int id) {
        try {
            if (id == Close) {
                ui.hide();
                return;
            }
            if (id == Quit) {
                done = true;
                return;
            }
            if (id == GoLarge)
                id = Home;
            if (id > 200)
                id -= 200;
            if (id >= Home && id <= Preferences) {
                if (ui.compact)
                    show(false, id);
                else {
                    ui.page = id;
                    ui.hot = ui.keyboard = 0;
                    ui.note.clear();
                    ui.placeEdit();
                    ui.redraw();
                }
                return;
            }
            auto& s = ui.scene ? *ui.scene : current();
            if (ui.compact)
                ui.hide();
            auto snow = []() {
                cfg.enabled = cfg.active = true;
                if (cfg.sky > Heavy) {
                    cfg.sky = Snow;
                    cfg.follow = false;
                }
            };
            if (id >= WeatherBase && id < WeatherBase + WeatherCount) {
                cfg.sky = id - WeatherBase;
                cfg.follow = false;
                cfg.enabled = cfg.active = true;
            } else if (id >= PaperBase && id < PaperBase + 10)
                wallpapers.selection = id - PaperBase;
            else if (id >= FolderBase && id < FolderBase + 7) {
                cfg.theme = id - FolderBase;
                if (cfg.decorated)
                    ui.toast(folders.toggle(true));
            }
            if (id >= Plow && id <= Demo)
                cfg.enabled = true;
            switch (id) {
            case Pause:
                cfg.enabled = !cfg.enabled;
                if (!cfg.enabled)
                    for (auto& o : screens)
                        o->s.cancel();
                break;
            case Focus:
                cfg.quiet = !cfg.quiet;
                break;
            case Awake:
                ui.awake = !ui.awake;
                SetThreadExecutionState(ui.awake ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED
                                                 : ES_CONTINUOUS);
                break;
            case ToggleWeather:
                cfg.active = !cfg.active;
                cfg.enabled = true;
                break;
            case ToggleFollow:
                if (cfg.follow) {
                    cfg.follow = false;
                    break;
                }
                [[fallthrough]];
            case Search: {
                wchar_t city[81]{};
                GetWindowText(ui.edit, city, 81);
                if (!*city) {
                    SetFocus(ui.edit);
                    ui.toast(L"Type a city to follow its weather.");
                    break;
                }
                cfg.city = city;
                cfg.follow = cfg.enabled = true;
                weather.next = 0;
                weather.poll();
                break;
            }
            case Reset:
                for (auto& o : screens) {
                    o->s.clear();
                    o->s.stacks.clear();
                    o->s.cancel();
                }
                break;
            case Plow:
                snow();
                for (auto& o : screens)
                    o->s.plough();
                break;
            case Drive:
                snow();
                s.drive = !s.drive;
                s.ploughTime = -1;
                s.px = 36;
                s.py = s.ground;
                break;
            case Fight:
                snow();
                s.fight = !s.fight;
                s.fightTime = 0;
                break;
            case Icicles:
                snow();
                cfg.icicles = !cfg.icicles;
                break;
            case Blower:
                snow();
                cfg.blower = !cfg.blower;
                break;
            case WriteSnow:
                snow();
                s.write = !s.write;
                if (s.write)
                    ui.hide();
                break;
            case Freeze:
                ui.hide();
                if (s.ice.active())
                    s.ice.melt(s.mouse);
                else
                    s.ice.freeze();
                break;
            case Fire:
                cfg.fire = !cfg.fire;
                break;
            case Lights:
                cfg.lights = !cfg.lights;
                break;
            case Beat:
                cfg.beat = !cfg.beat;
                cfg.lights = true;
                break;
            case Call:
                s.santa();
                break;
            case Bury:
                ui.hide();
                snow();
                for (auto& o : screens)
                    o->s.blizzard();
                break;
            case Yeti:
                if (s.hunt >= 0) {
                    s.dismiss();
                    break;
                }
                [[fallthrough]];
            case Demo:
                snow();
                s.sample();
                break;
            case Decorate:
                ui.toast(folders.toggle(!cfg.decorated));
                break;
            case Display:
                wallpapers.display = (wallpapers.display + 1) % (2 + int(wallpapers.ids.size()));
                break;
            case SetPaper:
                wallpapers.apply();
                ui.toast(L"Wallpaper set on " + wallpapers.target() + L".");
                break;
            case Power:
                cfg.saver = !cfg.saver;
                break;
            case Dnd:
                cfg.focus = !cfg.focus;
                break;
            case Remote:
                cfg.remote = !cfg.remote;
                break;
            case Share:
                cfg.capture = !cfg.capture;
                for (auto& o : screens)
                    o->capturePolicy();
                break;
            case AutoPlow:
                cfg.scheduled = !cfg.scheduled;
                break;
            case Flyby:
                cfg.spontaneous = !cfg.spontaneous;
                break;
            case Hour:
                cfg.hour = (cfg.hour + 1) % 24;
                break;
            case Minute:
                cfg.minute = (cfg.minute + 5) % 60;
                break;
            case Startup:
                cfg.autostart = startup(!cfg.autostart);
                break;
            case Keys:
                cfg.allowKeys = !cfg.allowKeys;
                hotkeys();
                break;
            case KeyChoice:
                do {
                    cfg.hotkey = 'A' + (cfg.hotkey - 'A' + 1) % 26;
                } while (cfg.hotkey == 'P');
                hotkeys();
                break;
            }
            nextCheck = 0;
            save();
            ui.redraw();
        } catch (exception& e) {
            ui.toast(toWide(e.what()));
        }
    }
    void start(bool background) {
        HINSTANCE instance = GetModuleHandle(nullptr);
        auto reg = [&](LPCWSTR name, WNDPROC proc, UINT style, HBRUSH bg) {
            WNDCLASSEX wc{sizeof wc};
            wc.hInstance = instance;
            wc.lpfnWndProc = proc;
            wc.lpszClassName = name;
            wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
            wc.hbrBackground = bg;
            wc.style = style;
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            if (!RegisterClassEx(&wc))
                throw runtime_error("Window registration failed");
        };
        reg(MainClass, WndProc, 0, nullptr);
        reg(PaintClass, DefWindowProc, 0, nullptr);
        reg(InputClass, HitProc, CS_DBLCLKS, (HBRUSH)GetStockObject(BLACK_BRUSH));
        main = CreateWindowEx(WS_EX_TOOLWINDOW, MainClass, AppName, WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                              instance, this);
        if (!main)
            throw runtime_error("Control window creation failed");
        ui.hwnd = main;
        ui.action = [&](int id) { choose(id); };
        SetProp(main, L"Cozy.Panel", &ui);
        BOOL dark = TRUE;
        int corners = 2;
        DwmSetWindowAttribute(main, 20, &dark, sizeof dark);
        DwmSetWindowAttribute(main, 33, &corners, sizeof corners);
        ui.edit = CreateWindowEx(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 1, 1, main,
                                 (HMENU)4, instance, nullptr);
        SetWindowSubclass(ui.edit, Editor, 1, (DWORD_PTR)this);
        SendMessage(ui.edit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter a city");
        ui.tooltip =
            CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0,
                           0, 0, 0, main, nullptr, instance, nullptr);
        TOOLINFO ti{sizeof ti};
        ti.hwnd = main;
        ti.uId = 1;
        ti.uFlags = TTF_SUBCLASS;
        ti.rect = {0, 0, 4000, 4000};
        ti.lpszText = (LPWSTR)L"CozyWindows";
        SendMessage(ui.tooltip, TTM_ADDTOOL, 0, (LPARAM)&ti);
        SendMessage(ui.tooltip, TTM_SETMAXTIPWIDTH, 0, 320);
        refresh();
        tracker.start(main);
        notify();
        hotkeys();
        try {
            using M = winrt::Windows::UI::Shell::FocusSessionManager;
            if (M::IsSupported()) {
                focus = M::GetDefault();
                focusAvailable = true;
            }
        } catch (...) {
        }
        if (!smoke)
            sound.init();
        if (!background) {
            ui.welcome = cfg.first;
            show(false, Home, false);
            cfg.first = false;
            save();
        }
        startTime = GetTickCount64();
    }
    void policy() {
        QUERY_USER_NOTIFICATION_STATE state = QUNS_ACCEPTS_NOTIFICATIONS;
        SHQueryUserNotificationState(&state);
        bool inFocus = false;
        if (focusAvailable)
            try {
                inFocus = focus.IsFocusActive();
            } catch (...) {
                focusAvailable = false;
            }
        dnd = state == QUNS_RUNNING_D3D_FULL_SCREEN || state == QUNS_PRESENTATION_MODE ||
              state == QUNS_NOT_PRESENT ||
              (cfg.focus && (inFocus || state == QUNS_BUSY || state == QUNS_QUIET_TIME)) ||
              (cfg.remote && GetSystemMetrics(SM_REMOTESESSION));
        BOOL a = TRUE;
        SystemParametersInfo(SPI_GETCLIENTAREAANIMATION, 0, &a, 0);
        reduce = !a;
        SYSTEM_POWER_STATUS power{};
        GetSystemPowerStatus(&power);
        saving = cfg.saver || power.SystemStatusFlag || reduce;
        SYSTEMTIME now{};
        GetLocalTime(&now);
        int day = now.wYear * 10000 + now.wMonth * 100 + now.wDay;
        if (cfg.scheduled && cfg.enabled && !smoke && night != day && cfg.hour == now.wHour &&
            cfg.minute == now.wMinute) {
            night = day;
            for (auto& o : screens)
                o->s.plough();
        }
        if (!smoke && weather.poll()) {
            save();
            ui.redraw();
        }
    }
    // DefWindowProc runs a nested message loop while the user holds the title
    // bar. The outer animation pump cannot run again until they release it.
    // Paint from committed WM_MOVE coordinates, and keep flakes advancing
    // from a timer if the user holds the window still during the drag.
    void dragFrame(bool moved) {
        if (moved)
            WindowTracker::dirty = true;
        if (!movingPanel || inFrame || screens.empty() || !cfg.enabled || done)
            return;
        try {
            tick();
        } catch (const exception&) {
            // Leave graphics recovery to the normal message pump.
            recreate = true;
            movingPanel = false;
            KillTimer(main, MoveTimer);
        }
    }
    DWORD tick() {
        if (inFrame)
            return 16;
        inFrame = true;
        struct Guard {
            bool& busy;
            ~Guard() { busy = false; }
        } guard{inFrame};
        auto ms = ULONGLONG(
            chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch())
                .count());
        if (recreate)
            refresh();
        if (!movingPanel && ms >= nextCheck) {
            policy();
            nextCheck = ms + 700;
        }
        if (!movingPanel && ms >= nextIcons && cfg.enabled && !dnd) {
            tracker.desktop();
            nextIcons = ms + 6000;
        }
        if (cfg.enabled && !dnd && (ms >= nextWindows || WindowTracker::dirty || heldKey(VK_LBUTTON))) {
            tracker.capture();
            nextWindows = ms + 205;
            for (auto& o : screens)
                o->s.sync(tracker.project(o->monitor));
        }
        bool off = !cfg.enabled || tracker.fullscreen || dnd;
        if (smoke)
            off = false;
        if (off != blocked) {
            blocked = off;
            ui.paused = off;
            ui.redraw();
        }
        if (!smoke) {
            bool moving = any_of(screens.begin(), screens.end(), [](auto& o) { return o->s.moving(); });
            sound.update(off, moving);
        }
        if (IsWindowVisible(main) && ms >= nextUI) {
            if (!reduce)
                ui.anim += .07f;
            ui.redraw();
            nextUI = ms + (ui.page == Home || ui.page == Sky ? 75 : 350);
        }
        if (off) {
            for (auto& o : screens)
                o->hide();
            return 140;
        }
        sound.listen();
        LASTINPUTINFO last{sizeof last};
        GetLastInputInfo(&last);
        float idle = (GetTickCount() - last.dwTime) * .001f;
        if (idleTest)
            idle = 160;
        bool slow = (saving || idle > 60 || cfg.quiet) && !smoke;
        float dt = clamp((DWORD(ms) - lastFrame) * .001f, .002f, .068f);
        lastFrame = DWORD(ms);
        bool shift = heldKey(VK_SHIFT), alt = heldKey(VK_MENU), escape = heldKey(VK_ESCAPE);
        POINT pos{};
        GetCursorPos(&pos);
        for (auto& o : screens) {
            auto& s = o->s;
            s.reduced = reduce || cfg.quiet;
            s.eco = saving || cfg.quiet;
            if (escape && !esc)
                s.cancel();
            o->frame(dt, idle, pos, shift, alt, ms >= topTime, smoke);
            if (smoke && frames == 24) {
                auto& m = o->monitor;
                POINT spot{m.bounds.left + LONG(8 * m.scale), m.bounds.top + LONG(8 * m.scale)};
                HDC screen = GetDC(nullptr);
                auto col = GetPixel(screen, spot.x, spot.y);
                ReleaseDC(nullptr, screen);
                if (abs(int(GetRValue(col)) - 51) < 12 && abs(int(GetGValue(col)) - 238) < 12 &&
                    abs(int(GetBValue(col)) - 183) < 12)
                    probes++;
                auto under = WindowFromPoint(spot);
                if (under != o->output && under != o->hit)
                    through++;
            }
        }
        ++frames;
        esc = escape;
        if (ms >= topTime)
            topTime = ms + 1300;
        if (smoke && GetTickCount64() - startTime > (idleTest ? 5000 : 2500))
            done = true;
        if (idle > 100 && (!smoke || idleTest) && !cfg.fire && !cfg.lights)
            return 67;
        if (!cfg.active && !cfg.fire && !cfg.lights && idle > 2 && !smoke)
            return 67;
        return slow ? 33 : 16;
    }
    int run() {
        using Clock = chrono::steady_clock;
        auto due = Clock::now();
        int failures = 0;
        HANDLE timer =
            CreateWaitableTimerEx(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        while (!done) {
            MSG msg;
            int count = 0;
            while (count++ < 100 && PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    done = true;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
            if (done)
                break;
            auto now = Clock::now();
            if (now >= due) {
                try {
                    auto interval = tick();
                    // Keep the frame cadence anchored across sub-millisecond timer jitter.
                    if (now - due > chrono::milliseconds(4))
                        due = now;
                    due += chrono::microseconds(interval == 16 ? 16666 : interval * 1000);
                    failures = 0;
                } catch (const exception&) {
                    if (++failures > 2)
                        throw;
                    ui.scene = nullptr;
                    screens.clear();
                    ui.window.Reset();
                    ui.view = {};
                    gfx = Graphics{};
                    gfx.init();
                    refresh();
                    due = now + chrono::milliseconds(200);
                }
            }
            auto remain = chrono::duration_cast<chrono::microseconds>(due - Clock::now()).count();
            if (remain > 0) {
                LARGE_INTEGER relative{};
                relative.QuadPart = -remain * 10;
                if (timer && SetWaitableTimer(timer, &relative, 0, nullptr, nullptr, FALSE))
                    MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                else
                    MsgWaitForMultipleObjectsEx(0, nullptr, DWORD(remain / 1000 + 1), QS_ALLINPUT,
                                                MWMO_INPUTAVAILABLE);
            }
        }
        if (timer)
            CloseHandle(timer);
        return 0;
    }
    ~Application() {
        if (!smoke)
            Shell_NotifyIcon(NIM_DELETE, &icon);
        if (ui.awake)
            SetThreadExecutionState(ES_CONTINUOUS);
        if (main) {
            RemoveProp(main, L"Cozy.Panel");
            UnregisterHotKey(main, 1);
            UnregisterHotKey(main, 2);
            DestroyWindow(main);
        }
        if (ui.editFont)
            DeleteObject(ui.editFont);
    }
};
LRESULT CALLBACK Editor(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data) {
    auto app = (Application*)data;
    if (msg == WM_KEYDOWN) {
        if (wp == VK_RETURN) {
            app->choose(Search);
            return 0;
        }
        if (wp == VK_ESCAPE || wp == VK_TAB) {
            SetFocus(app->main);
            app->ui.key(wp);
            return 0;
        }
    }
    return DefSubclassProc(h, msg, wp, lp);
}
LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE)
        SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCT*)lp)->lpCreateParams);
    auto app = (Application*)GetWindowLongPtr(h, GWLP_USERDATA);
    if (!app)
        return DefWindowProc(h, msg, wp, lp);
    auto& ui = app->ui;
    P p = {GET_X_LPARAM(lp) / ui.scale, GET_Y_LPARAM(lp) / ui.scale};
    try {
        if (msg == app->taskbarCreated) {
            app->notify();
            return 0;
        }
        switch (msg) {
        case WM_GETOBJECT:
            if (LONG(lp) == OBJID_CLIENT && ui.hwnd) {
                auto provider = new PanelAccessibility(h, &ui);
                auto reply = LresultFromObject(IID_IAccessible, wp, provider);
                provider->Release();
                return reply;
            }
            break;
        case AccessibleAction:
            if (IsWindowVisible(h) && ui.find(int(wp)))
                app->choose(int(wp));
            return 0;
        case WM_ENTERSIZEMOVE:
            app->movingPanel = true;
            SetTimer(h, Application::MoveTimer, 16, nullptr);
            app->dragFrame(true);
            return 0;
        case WM_MOVE:
            app->dragFrame(true);
            return 0;
        case WM_TIMER:
            if (wp == Application::MoveTimer) {
                app->dragFrame(false);
                return 0;
            }
            break;
        case WM_EXITSIZEMOVE:
            KillTimer(h, Application::MoveTimer);
            app->dragFrame(true);
            app->movingPanel = false;
            WindowTracker::dirty = true;
            return 0;
        case WM_NCHITTEST:
            if (!ui.compact) {
                POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                ScreenToClient(h, &pt);
                if (pt.y < 98 * ui.scale && pt.x < 897 * ui.scale)
                    return HTCAPTION;
            }
            return HTCLIENT;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(h, &ps);
            try {
                if (ui.hwnd)
                    ui.render();
            } catch (...) {
                EndPaint(h, &ps);
                throw;
            }
            EndPaint(h, &ps);
            return 0;
        }
        case WM_DISPLAYCHANGE:
            app->recreate = true;
            return 0;
        case WM_SETTINGCHANGE:
            if (wp == SPI_SETWORKAREA)
                app->recreate = true;
            return 0;
        case WM_DPICHANGED:
            if (ui.hwnd && IsWindowVisible(h)) {
                auto rect = (RECT*)lp;
                ui.scale = HIWORD(wp) / 96.f;
                ui.window.Reset();
                ui.view = {};
                SetWindowPos(h, nullptr, rect->left, rect->top, int(ui.width() * ui.scale),
                             int(ui.height() * ui.scale), SWP_NOZORDER | SWP_NOACTIVATE);
                ui.placeEdit();
                ui.redraw();
            }
            return 0;
        case WM_MOUSEMOVE:
            ui.mouseMove(p);
            return 0;
        case WM_LBUTTONDOWN:
            ui.click(p, true);
            return 0;
        case WM_LBUTTONUP:
            ui.click(p, false);
            return 0;
        case WM_KEYDOWN:
            ui.key(wp);
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wp) == WA_INACTIVE && ui.compact)
                ui.hide();
            return 0;
        case WM_CLOSE:
            ui.hide();
            return 0;
        case WM_ENDSESSION:
            if (wp)
                app->done = true;
            return 0;
        case WM_HOTKEY:
            app->choose(wp == 1 ? Pause : Plow);
            return 0;
        case TrayMsg:
            if (lp == WM_LBUTTONUP || lp == WM_RBUTTONUP || lp == NIN_KEYSELECT || lp == NIN_SELECT)
                app->show(true);
            return 0;
        case Reveal:
            app->show(false);
            return 0;
        }
    } catch (const exception& e) {
        app->done = true;
        OutputDebugStringA(e.what());
    }
    return DefWindowProc(h, msg, wp, lp);
}
