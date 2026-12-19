#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlguid.h>
#include <exdisp.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <d3d11.h>
#include <d2d1_1.h>
#include <d2d1helper.h>
#include <dwrite.h>
#include <dcomp.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <xaudio2.h>
#include <winhttp.h>
#include <appmodel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.ApplicationModel.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <filesystem>
#include <format>
#include <map>
#include <set>
#include <random>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <numeric>
#include <memory>
#include <optional>
#include <chrono>
#include <string>
#include <stdexcept>
using namespace Microsoft::WRL;
using namespace std;
namespace fs = std::filesystem;
using P = D2D1_POINT_2F;
using R = D2D1_RECT_F;
using Mat = D2D1::Matrix3x2F;
using Key = uintptr_t;
constexpr float pi = 3.14159265f;
inline float unit(float x) {
    return clamp(x, 0.f, 1.f);
}
inline float smooth(float x) {
    x = unit(x);
    return x * x * (3 - 2 * x);
}
inline float dist(P a, P b) {
    return hypotf(a.x - b.x, a.y - b.y);
}
inline bool inside(R r, P p) {
    return p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom;
}
inline R box(float x, float y, float w, float h) {
    return {x, y, x + w, y + h};
}
inline R inset(R r, float d) {
    return {r.left + d, r.top + d, r.right - d, r.bottom - d};
}
mt19937 rng{0xAF113};
float rnd(float a = 0, float b = 1) {
    return a + (b - a) * float(rng() >> 8) / 16777216.f;
}
float wave(float x) {
    return .5f + .5f * sinf(x);
}
void check(HRESULT h) {
    if (FAILED(h))
        throw runtime_error(format("Windows error 0x{:08X}", unsigned(h)));
}
fs::path home;
wstring exePath() {
    wstring s(32768, 0);
    s.resize(GetModuleFileName(nullptr, s.data(), (DWORD)s.size()));
    return s;
}
wstring toWide(string s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}
string utf8(wstring_view s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    string b(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), b.data(), n, nullptr, nullptr);
    return b;
}
void atomicWrite(const fs::path& file, string_view bytes) {
    fs::create_directories(file.parent_path());
    fs::path temp = file;
    temp += L".cozy-new";
    {
        ofstream f(temp, ios::binary | ios::trunc);
        f.write(bytes.data(), bytes.size());
        f.close();
        if (!f)
            throw runtime_error("Unable to save file");
    }
    if (!MoveFileEx(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw runtime_error("Unable to replace file");
}
string readFile(const fs::path& file) {
    ifstream f(file, ios::binary);
    return string(istreambuf_iterator<char>(f), {});
}
enum Weather {
    Snow,
    Heavy,
    Rain,
    Storm,
    Leaves,
    Petals,
    Fireflies,
    Meteors,
    Mist,
    Cloud,
    Clear,
    WeatherCount
};
constexpr const wchar_t* skies[] = {L"Snow",      L"Heavy snow", L"Rain", L"Storm", L"Leaves", L"Petals",
                                    L"Fireflies", L"Meteors",    L"Mist", L"Cloud", L"Clear"};
constexpr const wchar_t* walls[] = {L"Cabin Light",
                                    L"The Lantern Path",
                                    L"Aurora on the Lake",
                                    L"Christmas Eve",
                                    L"The Snowbound Bookshop",
                                    L"By the Christmas Fire",
                                    L"Christmas Eve in the Valley",
                                    L"Rain on the Glasshouse",
                                    L"Breakfast on the Coast",
                                    L"One More Record"};
constexpr const wchar_t* themes[] = {L"Snowy",       L"Gift-wrapped",      L"Gingerbread",
                                     L"Frosted ice", L"Christmas sweater", L"Snowy cabin",
                                     L"Mix them all"};
namespace Assets {
constexpr int Sky = 100, Wall = 120, Folder = 140, Cat = 150, FolderIcon = 160;
string_view data(int id) {
    auto res = FindResource(nullptr, MAKEINTRESOURCE(id), RT_RCDATA);
    if (!res)
        throw runtime_error("Missing embedded artwork");
    return {static_cast<const char*>(LockResource(LoadResource(nullptr, res))), SizeofResource(nullptr, res)};
}
fs::path original(int i) {
    return home / L"Wallpapers" / (wstring(walls[i]) + L".jpg");
}
fs::path exportFile(int id, wstring extension) {
    fs::path file = home / L"Art" / (to_wstring(id) + extension);
    if (!fs::exists(file) || readFile(file) != data(id))
        atomicWrite(file, data(id));
    return file;
}
} // namespace Assets
// The offline build has no purchase requirement. Replace this hook with a store entitlement.
struct LicenseProvider {
    static bool unlocked() { return true; }
};
struct Settings {
    int sky = Snow, density = 100, amount = 100, volume = 42, ambience = 20, effects = 75, hour = 22,
        minute = 0, theme = 6, hotkey = 'W';
    bool enabled = true, active = true, scheduled = true, spontaneous = true, quiet = false, remote = true,
         focus = true, saver = false, follow = false, icicles = false, lights = false, beat = false,
         fire = false, blower = false, decorated = false, first = true, allowKeys = true, capture = false,
         autostart = false;
    wstring city;
    template <class F> void fields(F fn) {
#define FIELD(v, lo, hi) fn(#v, v, lo, hi)
        FIELD(sky, 0, 10);
        FIELD(density, 5, 1000);
        FIELD(amount, 0, 300);
        FIELD(volume, 0, 100);
        FIELD(ambience, 0, 100);
        FIELD(effects, 0, 100);
        FIELD(hour, 0, 23);
        FIELD(minute, 0, 59);
        FIELD(theme, 0, 6);
        FIELD(hotkey, 65, 90);
#define FLAG(v) FIELD(v, 0, 1)
        FLAG(enabled);
        FLAG(active);
        FLAG(scheduled);
        FLAG(spontaneous);
        FLAG(quiet);
        FLAG(remote);
        FLAG(focus);
        FLAG(saver);
        FLAG(follow);
        FLAG(icicles);
        FLAG(lights);
        FLAG(beat);
        FLAG(fire);
        FLAG(blower);
        FLAG(decorated);
        FLAG(first);
        FLAG(allowKeys);
        FLAG(capture);
        FLAG(autostart);
#undef FLAG
#undef FIELD
    }
    void load() {
        istringstream f(readFile(home / L"preferences.ini"));
        string line;
        while (getline(f, line)) {
            auto k = line.find('=');
            if (k == string::npos)
                continue;
            string name = line.substr(0, k), val = line.substr(k + 1);
            if (name == "city") {
                city = toWide(val).substr(0, 80);
                continue;
            }
            try {
                int v = stoi(val);
                fields([&](string key, auto& out, int lo, int hi) {
                    if (name == key)
                        out = clamp(v, lo, hi);
                });
            } catch (...) {
            }
        }
    }
    void save() {
        string s = "city=" + utf8(city) + "\n";
        fields([&](string key, auto v, int, int) { s += key + "=" + to_string(int(v)) + "\n"; });
        atomicWrite(home / L"preferences.ini", s);
    }
};
Settings cfg;

#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Shell.h>
#undef small
