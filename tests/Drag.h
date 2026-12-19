#pragma once
// Simulate the Windows modal move loop on our own real, nonactivating popup.
// Never call the normal animation pump between positions. This detects a stale
// roof even if a refresh after WM_EXITSIZEMOVE would otherwise mask the bug.
int dragCheck() {
    cfg = Settings{};
    cfg.sky = Heavy;
    cfg.density = 990;
    cfg.focus = false;
    Application app;
    app.smoke = true;
    app.start(true);
    app.show(false, Preferences, false);
    HWND h = app.main;
    RECT start{};
    GetWindowRect(h, &start);
    const auto mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    Overlay* target = nullptr;
    for (auto& o : app.screens)
        if (o->monitor.handle == mon)
            target = o.get();
    if (!target)
        throw runtime_error("Missing test monitor");
    const auto& m = target->monitor;
    app.tick();
    UpdateWindow(h);
    int matched = 0, steps = 0;
    float worst = 0;
    int firstFrame = app.frames;
    SendMessage(h, WM_ENTERSIZEMOVE, 0, 0);
    for (int i = 1; i <= 38; i++) {
        int dx = i <= 19 ? i * 3 : 57 - (i - 19) * 3;
        int dy = i <= 19 ? i * 5 : 95 - (i - 19) * 5;
        SetWindowPos(h, nullptr, start.left + dx, start.top + dy, 0, 0,
                     SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
        UpdateWindow(h);
        DwmFlush();
        RECT now{};
        GetWindowRect(h, &now);
        auto it = target->s.banks.find(Key(h));
        if (it == target->s.banks.end())
            throw runtime_error("Settings drift disappeared");
        POINT pt{now.left, now.top};
        P local = m.local(pt);
        auto& b = it->second;
        float error = dist(local, {b.x, b.y}) * m.scale;
        worst = max(worst, error);
        if (error < 1 && b.visible(local.x + 48) && b.top(local.x + 48) < b.y)
            matched++;
        ++steps;
    }
    SendMessage(h, WM_EXITSIZEMOVE, 0, 0);
    auto report = format("{}/{} live positions aligned, maximum roof error {:.2f}px, {} frames submitted "
                         "inside the move loop.\n",
                         matched, steps, worst, app.frames - firstFrame);
    atomicWrite(fs::absolute(L"build/drag.txt"), report);
    return matched == steps && app.frames - firstFrame >= steps && !app.movingPanel ? 0 : 4;
}
