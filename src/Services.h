#pragma once
#include "Core.h"
#include <future>
#include <shlwapi.h>
struct Forecast {
    wstring city, status;
    int sky = -1;
};
struct WeatherService {
    future<Forecast> pending;
    ULONGLONG next = 0;
    wstring status;
    struct Internet {
        HINTERNET h;
        ~Internet() {
            if (h)
                WinHttpCloseHandle(h);
        }
        operator HINTERNET() {
            if (!h)
                throw runtime_error("Connection failed");
            return h;
        }
    };
    static winrt::Windows::Data::Json::JsonObject fetch(const wchar_t* host, wstring url) {
        Internet session{
            WinHttpOpen(L"CozyWindows/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
        WinHttpSetTimeouts(session, 4000, 4000, 4000, 6000);
        Internet conn{WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0)};
        Internet req{
            WinHttpOpenRequest(conn, L"GET", url.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)};
        if (!WinHttpSendRequest(req, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(req, nullptr))
            throw runtime_error("Network unavailable");
        string result;
        char bytes[4096];
        DWORD n;
        while (WinHttpReadData(req, bytes, sizeof bytes, &n) && n && result.size() < 500000)
            result.append(bytes, n);
        return winrt::Windows::Data::Json::JsonObject::Parse(toWide(result));
    }
    static int fromCode(int code) {
        if (code >= 95)
            return Storm;
        if (code == 75 || code == 86)
            return Heavy;
        if ((code >= 71 && code <= 77) || code == 85)
            return Snow;
        if (code >= 51)
            return Rain;
        if (code >= 45)
            return Mist;
        return code > 1 ? Cloud : Clear;
    }
    static Forecast lookup(wstring city) {
        winrt::init_apartment();
        Forecast out{city, L"Weather unavailable. Check your connection."};
        try {
            wstring q;
            for (unsigned char ch : utf8(city)) {
                if (isalnum(ch))
                    q.push_back(ch);
                else
                    q += format(L"%{:02X}", ch);
            }
            auto where = fetch(L"geocoding-api.open-meteo.com", L"/v1/search?count=1&name=" + q);
            if (!where.HasKey(L"results"))
                out.status = L"No match. Try a nearby town.";
            else {
                auto loc = where.GetNamedArray(L"results").GetObjectAt(0);
                auto url = format(
                    L"/v1/forecast?latitude={:.3f}&longitude={:.3f}&current=weather_code,temperature_2m",
                    loc.GetNamedNumber(L"latitude"), loc.GetNamedNumber(L"longitude"));
                auto now = fetch(L"api.open-meteo.com", url).GetNamedObject(L"current");
                out.sky = fromCode(int(now.GetNamedNumber(L"weather_code")));
                out.status = format(L"{}, {}   ·   {:.0f}°C   ·   {}", loc.GetNamedString(L"name").c_str(),
                                    loc.GetNamedString(L"country_code").c_str(),
                                    now.GetNamedNumber(L"temperature_2m"), skies[out.sky]);
            }
        } catch (...) {
        }
        winrt::uninit_apartment();
        return out;
    }
    bool poll() {
        if (pending.valid() && pending.wait_for(chrono::seconds(0)) == future_status::ready) {
            auto f = pending.get();
            if (cfg.follow && cfg.city == f.city) {
                status = f.status;
                if (f.sky >= 0) {
                    cfg.sky = f.sky;
                    cfg.active = true;
                }
                next = GetTickCount64() + (f.sky >= 0 ? 1200000 : 180000);
                return true;
            }
        }
        if (!pending.valid() && cfg.follow && !cfg.city.empty() && GetTickCount64() >= next) {
            status = L"Checking the sky…";
            pending = async(launch::async, lookup, cfg.city);
            return true;
        }
        return false;
    }
} weather;
struct Wallpapers {
    int selection = 0, display = 0;
    ComPtr<IDesktopWallpaper> api;
    vector<wstring> ids;
    void enumerate() {
        ids.clear();
        if (!api)
            CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&api));
        UINT n = 0;
        if (api)
            api->GetMonitorDevicePathCount(&n);
        for (UINT i = 0; i < n; i++) {
            LPWSTR s = nullptr;
            if (SUCCEEDED(api->GetMonitorDevicePathAt(i, &s))) {
                ids.emplace_back(s);
                CoTaskMemFree(s);
            }
        }
        display = 0;
    }
    wstring target() {
        return display == 0   ? L"All displays"
               : display == 1 ? L"Span displays"
                              : format(L"Display {}", display - 1);
    }
    void apply() {
        if (!api)
            throw runtime_error("Windows wallpaper settings unavailable");
        auto p = Assets::original(selection);
        if (!fs::is_regular_file(p))
            p = Assets::exportFile(Assets::Wall + selection, L".jpg");
        check(api->SetPosition(display == 1 ? DWPOS_SPAN : DWPOS_FILL));
        check(api->SetWallpaper(display < 2 ? nullptr : ids.at(display - 2).c_str(), p.c_str()));
    }
} wallpapers;
struct FolderThemes {
    // Each backup is keyed by the volume and stable folder file ID, so renaming
    // a folder does not confuse restore. Never replace a subsequently edited INI.
    fs::path desktop() {
        PWSTR path = nullptr;
        check(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path));
        fs::path d = path;
        CoTaskMemFree(path);
        return d;
    }
    fs::path record(const fs::path& dir) {
        HANDLE h = CreateFile(dir.c_str(), FILE_READ_ATTRIBUTES,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                              FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            throw runtime_error("Folder unavailable");
        BY_HANDLE_FILE_INFORMATION info{};
        BOOL ok = GetFileInformationByHandle(h, &info);
        CloseHandle(h);
        if (!ok || !(info.nFileIndexLow || info.nFileIndexHigh))
            throw runtime_error("Folder identity unavailable");
        return home / L"Backups" /
               format(L"{:x}-{:x}-{:x}", info.dwVolumeSerialNumber, info.nFileIndexHigh, info.nFileIndexLow);
    }
    bool change(const fs::path& dir, int theme) {
        const auto ini = dir / L"desktop.ini", backup = record(dir), meta = backup / L"attributes",
                   before = backup / L"original", after = backup / L"applied";
        DWORD folderBits = GetFileAttributes(dir.c_str()), iniBits = GetFileAttributes(ini.c_str());
        if (folderBits == INVALID_FILE_ATTRIBUTES ||
            folderBits & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM) &&
                !fs::exists(meta))
            return true;
        if (iniBits != INVALID_FILE_ATTRIBUTES &&
            (iniBits & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY) ||
             fs::file_size(ini) > 1048576))
            return false;
        string original;
        if (iniBits != INVALID_FILE_ATTRIBUTES) {
            original = readFile(ini);
            if (original.size() != fs::file_size(ini))
                return false;
        }
        if (fs::exists(meta)) {
            if (!fs::exists(after) || original != readFile(after))
                return false;
            DWORD oldFolder = 0, oldIni = 0;
            istringstream s(readFile(meta));
            if (!(s >> oldFolder >> oldIni))
                return false;
            if (theme < 0) {
                if (oldIni == INVALID_FILE_ATTRIBUTES) {
                    if (!DeleteFile(ini.c_str()))
                        return false;
                } else {
                    if (!fs::exists(before))
                        return false;
                    atomicWrite(ini, readFile(before));
                    SetFileAttributes(ini.c_str(), oldIni);
                }
                constexpr DWORD mask = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_SYSTEM;
                SetFileAttributes(dir.c_str(), (folderBits & ~mask) | (oldFolder & mask));
                fs::remove(meta);
                fs::remove(after);
                fs::remove(before);
                fs::remove(backup);
                SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATHW, dir.c_str(), nullptr);
                return true;
            }
        } else {
            if (theme < 0)
                return true;
            atomicWrite(before, original);
            atomicWrite(meta, format("{} {}", folderBits, iniBits));
        }
        auto file = Assets::exportFile(Assets::FolderIcon + theme, L".ico");
        // Construct the new file outside the folder, then swap atomically.
        auto working = backup / L"draft.ini";
        atomicWrite(working, original.empty() ? string("\xff\xfe", 2) : original);
        auto resource = file.wstring() + L",0";
        if (!WritePrivateProfileString(L".ShellClassInfo", L"IconResource", resource.c_str(),
                                       working.c_str()))
            return false;
        string contents = readFile(working);
        if (contents.empty())
            return false;
        atomicWrite(ini, contents);
        atomicWrite(after, contents);
        SetFileAttributes(ini.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
        SetFileAttributes(dir.c_str(), folderBits | FILE_ATTRIBUTE_READONLY);
        fs::remove(working);
        SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATHW, dir.c_str(), nullptr);
        return true;
    }
    wstring toggle(bool on) {
        int count = 0, skip = 0;
        for (auto& d : fs::directory_iterator(desktop(), fs::directory_options::skip_permission_denied)) {
            try {
                if (!d.is_directory() || GetFileAttributes(d.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
                    continue;
                if (change(d.path(), on ? (cfg.theme == 6 ? count % 6 : cfg.theme) : -1))
                    count++;
                else
                    skip++;
            } catch (...) {
                skip++;
            }
        }
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
        cfg.decorated = on || fs::exists(home / L"Backups") && !fs::is_empty(home / L"Backups");
        if (skip)
            return format(L"{} folders skipped. Check Backups for changes.", skip);
        return on ? L"Your folders are dressed for winter." : L"Original folder icons restored.";
    }
} folders;
bool startup(bool on) {
    UINT32 len = 0;
    if (GetCurrentPackageFullName(&len, nullptr) != APPMODEL_ERROR_NO_PACKAGE) {
        ShellExecute(nullptr, L"open", L"ms-settings:startupapps", nullptr, nullptr, SW_SHOW);
        return cfg.autostart;
    }
    constexpr auto path = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    if (!on) {
        auto res = RegDeleteKeyValue(HKEY_CURRENT_USER, path, L"CozyWindows");
        return res != ERROR_SUCCESS && res != ERROR_FILE_NOT_FOUND;
    }
    wstring cmd = L"\"" + exePath() + L"\" --background";
    return RegSetKeyValue(HKEY_CURRENT_USER, path, L"CozyWindows", REG_SZ, cmd.c_str(),
                          DWORD((cmd.size() + 1) * 2)) == ERROR_SUCCESS;
}
