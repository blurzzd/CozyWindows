#include "Application.h"
#include "../tests/Checks.h"
#include "../tests/Drag.h"
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR args, int) {
    auto cmd = wstring_view(args);
    bool idleTest = cmd == L"--idle-test";
    bool smoke = cmd == L"--smoke" || idleTest, test = cmd == L"--self-test" || cmd == L"--drag-test";
    try {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        if (cmd == L"--weather-test") {
            auto answer = async(launch::async, WeatherService::lookup, L"Budapest").get();
            atomicWrite(fs::absolute(L"build/weather.txt"), utf8(answer.status));
            return answer.sky < 0 ? 1 : 0;
        }
        INITCOMMONCONTROLSEX init{sizeof init, ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES};
        InitCommonControlsEx(&init);
        PWSTR base = nullptr;
        check(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &base));
        home = fs::path(base) / AppName;
        CoTaskMemFree(base);
        if (!smoke && !test) {
            HANDLE mutex = CreateMutex(nullptr, FALSE, L"Local\\CozyWindows.SingleInstance.1");
            if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
                if (auto hwnd = FindWindow(MainClass, nullptr))
                    PostMessage(hwnd, Reveal, 0, 0);
                return 0;
            }
            fs::create_directories(home);
            cfg.load();
            rng.seed(GetTickCount());
        }
        if (!LicenseProvider::unlocked())
            return 2;
        gfx.init();
        if (cmd == L"--drag-test")
            return dragCheck();
        if (test)
            return checks();
        Application app;
        app.smoke = smoke;
        app.idleTest = idleTest;
        app.start(cmd == L"--background" || smoke);
        int rc = app.run();
        if (smoke) {
            atomicWrite(fs::absolute(idleTest ? L"build/idle.txt" : L"build/smoke.txt"),
                        format("{} frames in {}s, {} monitors, {} windows, {} icon roofs, {} visible probe "
                               "pixels, {} click-through probes\n",
                               app.frames, idleTest ? 5.0 : 2.5, app.screens.size(),
                               app.tracker.windows.size(), app.tracker.icons.size(), app.probes,
                               app.through));
            if (!app.frames || app.probes != app.screens.size() || app.through != app.screens.size())
                return 3;
        }
        return rc;
    } catch (exception& e) {
        if (smoke || test) {
            ofstream("build/failure.txt") << e.what();
            return 1;
        }
        MessageBox(nullptr, toWide(e.what()).c_str(), AppName, MB_ICONERROR | MB_OK);
        return 1;
    }
}
