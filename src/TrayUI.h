#pragma once
#include "Toys.h"
#include "Services.h"
enum Action {
    Home = 1,
    Toys,
    Sky,
    Christmas,
    Papers,
    Preferences,
    Focus,
    Awake,
    Close,
    Quit,
    Pause,
    ToggleWeather,
    ToggleFollow,
    Search,
    GoLarge,
    Reset,
    Plow,
    Drive,
    Fight,
    Icicles,
    WriteSnow,
    Blower,
    Freeze,
    Fire,
    Lights,
    Call,
    Bury,
    Yeti,
    Beat,
    Demo,
    Decorate,
    Display,
    SetPaper,
    Power,
    Dnd,
    Remote,
    Share,
    Flyby,
    AutoPlow,
    Hour,
    Minute,
    Startup,
    Keys,
    KeyChoice,
    Density,
    Amount,
    Volume,
    Ambience,
    Effects,
    WeatherBase = 100,
    PaperBase = 120,
    FolderBase = 140
};
constexpr int cream = 0xfff0da, gold = 0xf5c777, soft = 0xceafa3, red = 0xe41740, card = 0x42241f;
struct Item {
    int id;
    R r;
    wstring name;
    int* value = nullptr;
    int lo = 0, hi = 0;
};
struct TrayUI {
    HWND hwnd{}, edit{}, tooltip{};
    HFONT editFont{};
    vector<Item> items;
    ComPtr<ID2D1HwndRenderTarget> window;
    Canvas view;
    int page = Home, hot = 0, keyboard = 0, drag = 0, pressed = 0;
    bool compact = false, awake = false, welcome = false;
    float scale = 1, anim = 0;
    wstring note;
    ULONGLONG expire = 0;
    function<void(int)> action;
    CharacterSystem* scene{};
    bool paused = false;
    float width() const { return compact ? 336.f : 952.f; }
    float height() const { return compact ? 614.f : 634.f; }
    void redraw() {
        if (hwnd)
            InvalidateRect(hwnd, nullptr, FALSE);
    }
    void toast(wstring s) {
        note = move(s);
        expire = GetTickCount64() + 4800;
        redraw();
    }
    Item* find(int id) {
        for (auto& it : items)
            if (it.id == id)
                return &it;
        return nullptr;
    }
    int hit(P p) {
        for (auto& it : items)
            if (inside(it.r, p))
                return it.id;
        return 0;
    }
    void add(int id, R r, wstring label) { items.push_back({id, r, move(label)}); }
    bool hover(int id) { return hot == id || keyboard == id; }
    void button(Canvas& c, int id, R r, wstring name, bool on = false, int glyph = 0, float size = 13) {
        bool over = hover(id);
        if (on)
            c.wash(r, over ? 0xff4162 : 0xf4214a, 0xc00630, 1, 8);
        else
            c.rect(r, over ? 0x673c30 : 0x492c26, .82f, 8);
        c.border(inset(r, .5f), on ? 0xff7694 : gold, over ? .65f : .2f, 8);
        auto t = r;
        if (glyph) {
            c.icon(glyph, {r.left + 8, r.top, r.left + 31, r.bottom}, 15, on ? cream : gold);
            t.left += 24;
        }
        c.text(name, t, size, cream, 600, 0, 1);
        add(id, r, name);
    }
    void toggle(Canvas& c, int id, float x, float y, bool on, wstring name) {
        auto r = box(x, y, 39, 22);
        c.rect(r, on ? red : hover(id) ? 0x957366 : 0x76544a, 1, 11);
        c.circle(x + (on ? 28 : 11), y + 11, 8.4f, 0xfff9ed);
        add(id, inset(r, -4), name + (on ? L" on" : L" off"));
    }
    void slider(Canvas& c, int id, float x, float y, float width, wstring name, int& val, int lo = 0,
                int hi = 100) {
        c.text(name, box(x, y, width - 64, 21), 13, cream, 600);
        c.text(to_wstring(val) + L"%", box(x + width - 70, y, 70, 21), 13, gold, 600, 0, 2);
        float fill = width * float(val - lo) / (hi - lo);
        c.rect(box(x, y + 33, width, 5), 0x6a483e, 1, 3);
        c.rect(box(x, y + 33, fill, 5), red, 1, 3);
        c.circle(x + fill, y + 35.5f, hover(id) ? 8.f : 6.f, cream);
        items.push_back({id, box(x, y + 22, width, 26), name + L" " + to_wstring(val) + L"%", &val, lo, hi});
    }
    void title(Canvas& c, wstring name, wstring sub) {
        c.text(name, box(222, 28, 655, 49), 32, cream, 700, 1);
        c.text(sub, box(223, 77, 688, 24), 13.5f, soft);
    }
    void side(Canvas& c) {
        c.wash({0, 0, 194, 634}, 0x210d11, 0x14080c);
        c.line(194, 0, 194, 634, gold, 1, .16f);
        c.glow(95, 55, 96, 79, 0xdb5634, .17f);
        c.image(Assets::Folder + 5, box(73, 24, 48, 48));
        c.text(L"CozyWindows", box(0, 77, 194, 30), 20, gold, 700, 1, 1);
        c.line(40, 119, 154, 119, gold, .8f, .3f);
        c.star(97, 119, 4, gold);
        int order[] = {Home, Toys, Sky, Focus, Awake, Christmas, Papers, Preferences};
        int glyph[] = {0xe80f, 0x10000, 0xe753, 0xe708, 0xe706, 0x10002, 0xeb9f, 0xe713};
        const wchar_t* names[] = {L"Home",       L"Winter Toys", L"Weather",    L"Focus",
                                  L"Keep Awake", L"Christmas",   L"Wallpapers", L"Settings"};
        for (int j = 0; j < 8; j++) {
            float y = 142 + j * 43.f;
            auto r = box(12, y, 170, 38);
            int id = order[j];
            if (page == id)
                c.wash(r, 0xed1740, 0xc1072c, 1, 9);
            else if (hover(id))
                c.rect(r, 0x643632, .55f, 9);
            c.icon(glyph[j], box(22, y, 23, 38), 16, page == id ? cream : gold);
            c.text(names[j], box(55, y, 123, 38), 14, cream, 600);
            if ((id == Focus && cfg.quiet) || (id == Awake && awake))
                c.circle(166, y + 19, 3, gold);
            add(id, r, names[j]);
        }
        c.line(22, 525, 172, 525, gold, 1, .2f);
        button(c, Pause, box(16, 546, 162, 36), cfg.enabled ? L"Pause effects" : L"Resume effects", false,
               cfg.enabled ? 0xe769 : 0xe768);
        c.text(L"Quit CozyWindows", box(16, 587, 162, 30), 12, hover(Quit) ? cream : soft, 400, 0, 1);
        add(Quit, box(16, 587, 162, 32), L"Quit CozyWindows");
        c.icon(0xe711, box(905, 12, 34, 34), 13, hover(Close) ? cream : soft);
        add(Close, box(905, 12, 34, 34), L"Close to tray");
    }
    void homePage(Canvas& c) {
        title(c, welcome ? L"Welcome to CozyWindows" : L"Home",
              welcome ? L"Find the little cabin in your system tray whenever you want a change."
                      : L"Weather, snow and a little mischief on your desktop.");
        R r = box(222, 116, 701, 238);
        c.image(Assets::Sky + cfg.sky, r, 1, true, 14);
        c.glow(355, 312, 455, 255, 0x0e081a, .85f);
        c.rect(r, 0x160c16, .1f, 14);
        c.border(r, 0xffcc98, .3f, 14);
        if (cfg.sky <= Heavy && cfg.active) {
            for (int j = 0; j < 150; j++) {
                float x = 237 + fmodf(j * 118.033f + 6 * sinf(anim + j), 668),
                      y = 124 + fmodf(49.68f * j + anim * (13 + j % 27), 220);
                c.circle(x, y, .5f + j % 4 * .39f, 0xffffff, .75f);
            }
            Art::plough(c, 810 + sinf(anim * .48f) * 31, 338, .83f, 1, anim, true);
        }
        c.rect(box(242, 135, 150, 29), 0x1e0e1b, .73f, 14);
        bool running = cfg.enabled && cfg.active && !paused;
        c.circle(258, 149, 3.8f, running ? 0x92edb5 : gold);
        c.text(!cfg.enabled ? L"Effects paused"
               : paused     ? L"Auto-paused"
               : cfg.active ? L"Weather is on"
                            : L"Weather is off",
               box(270, 135, 120, 28), 12.5f, cream, 600);
        c.text(skies[cfg.sky], box(247, 237, 514, 55), 38, 0xfff7e9, 700, 1);
        c.text(cfg.follow ? weather.status
                          : L"Hold Alt and drag through snow. Stack three balls to make a snowman.",
               box(249, 295, 536, 32), 13.6f, cream, 500);
        toggle(c, ToggleWeather, 857, 140, cfg.active, L"Weather");
        slider(c, Density, 226, 372, 692, L"Weather intensity", cfg.density, 5, 1000);
        int quick[] = {Snow, Heavy, Rain, Leaves, Storm};
        for (int i = 0; i < 5; i++)
            button(c, WeatherBase + quick[i], box(222 + i * 109.f, 437, 102, 36), skies[quick[i]],
                   cfg.sky == quick[i] && !cfg.follow, 0, 12.7f);
        button(c, Sky + 200, box(767, 437, 156, 36), L"All weather", false, 0xe753);
        c.text(L"New this winter", box(222, 490, 470, 35), 19, cream, 700, 1);
        button(c, Call, box(222, 538, 161, 53), L"Call Santa", false, 0x10001);
        button(c, Plow, box(392, 538, 170, 53), L"Send the plough", false, 0xe804);
        button(c, Demo, box(571, 538, 169, 53), L"Build a snowman", false, 0x10004);
        button(c, Toys + 200, box(749, 538, 174, 53), L"Winter Toys", true, 0xe8a9);
    }
    void toyPage(Canvas& c) {
        title(c, L"Winter Toys",
              L"Play with the snow on your windows and taskbar. Press Esc to put a toy away.");
        struct Toy {
            int id, glyph;
            wstring name, help;
            bool on = false;
        };
        bool yeti = scene && scene->hunt >= 0;
        Toy t[] = {
            {Call, 0x10001, L"Call Santa", L"Watch the sky, then click his present."},
            {Bury, 0x10000, L"Bury my desktop in snow", L"Get snowed in. The plough will dig you out."},
            {Freeze, 0x10000, L"Freeze the screen", L"Scrape with the pointer. Double-click to thaw.",
             scene && scene->ice.active()},
            {Fire, 0x10003, L"Light the fireplace", L"A soft crackle and warmth to melt the snow.", cfg.fire},
            {Lights, 0xe706, L"Christmas light show", L"String fairy lights along every window.", cfg.lights},
            {Beat, 0xe8d6, L"Follow the beat", L"Use the sound level of your audio output.", cfg.beat},
            {Drive, 0xe804, L"Drive the snowplough", L"Chase the pointer from ledge to ledge.",
             scene && scene->drive},
            {Fight, 0xe716, L"Snowball fight", L"Two rivals meet on the taskbar.", scene && scene->fight},
            {Blower, 0x10006, L"Snowblower", L"Hold Shift and sweep the pointer.", cfg.blower},
            {Icicles, 0x10005, L"Icicles", L"Let them grow, then click or flick them.", cfg.icicles},
            {Yeti, 0x10007, yeti ? L"Send him home" : L"Meet the yeti",
             L"Build a snowman. Tap the yeti three times.", yeti},
            {WriteSnow, 0xe70f, L"Write in the snow", L"Drag to draw. Your marks fade slowly.",
             scene && scene->write}};
        c.text(L"New this winter", box(222, 112, 400, 27), 17, cream, 700);
        for (int i = 0; i < 12; i++) {
            auto& a = t[i];
            float x = 222 + 237.f * (i % 3), y = 150 + 108.f * (i / 3);
            auto r = box(x, y, 226, 98);
            bool over = hover(a.id);
            c.wash(r, over ? 0x64372a : 0x40241f, over ? 0x472722 : 0x311b19, .9f, 12);
            c.border(r, a.on ? 0xfb3c5a : gold, a.on ? .92f : over ? .6f : .22f, 12);
            c.circle(x + 25, y + 27, 15.5f, a.on ? red : 0x593421);
            c.icon(a.glyph, box(x + 9, y + 11, 32, 32), 16, a.on ? cream : gold);
            c.text(a.name, box(x + 47, y + 7, 176, 39), 13.5f, cream, 650, 0, 0, 1, true);
            c.text(a.help, box(x + 13, y + 45, 201, 43), 12.6f, soft, 400, 0, 0, 1, true);
            add(a.id, r, a.name + L". " + a.help);
        }
        button(c, Plow, box(222, 587, 226, 32), L"Send the snowplough", false, 0xe804);
        button(c, Demo, box(459, 587, 226, 32), L"Build a snowman", false, 0x10004);
        button(c, Reset, box(696, 587, 226, 32), L"Clear the snow", false, 0xe777);
    }
    void weatherPage(Canvas& c) {
        title(c, L"Weather", L"Choose a scene or follow the weather in a city. Forecasts by Open-Meteo.");
        for (int i = 0; i < 11; i++) {
            float x = 222 + i % 4 * 178.f, y = 116 + i / 4 * 117.f;
            R r = box(x, y, 166, 105);
            c.image(Assets::Sky + i, r, 1, true, 10);
            c.rect(box(x + 6, y + 71, 154, 28), 0x150e18, .76f, 7);
            c.text(skies[i], box(x + 13, y + 71, 145, 27), 13, cream, 600);
            if (i <= Heavy)
                for (int j = 0; j < (i == Snow ? 18 : 47); j++)
                    c.circle(x + 9 + fmodf(67.93f * j, 146), y + 5 + fmodf(31.92f * j + anim * 19, 67),
                             1 + j % 2 * .5f, 0xffffff, .85f);
            int id = WeatherBase + i;
            if (hover(id) || (cfg.sky == i && !cfg.follow))
                c.border(r, cfg.sky == i ? red : gold, 1, 10, 2.6f);
            add(id, r, skies[i]);
        }
        c.text(L"Follow my city", box(223, 471, 400, 30), 18, cream, 700, 1);
        toggle(c, ToggleFollow, 879, 476, cfg.follow, L"Follow my city");
        c.rect(box(222, 512, 524, 41), 0xfff6e8, 1, 7);
        button(c, Search, box(758, 512, 164, 41), L"Use this city", true, 0xe721);
        c.text(cfg.follow ? weather.status : L"Enter a city name. Searching sends it to Open-Meteo.",
               box(223, 564, 700, 30), 13, soft);
    }
    void christmasPage(Canvas& c) {
        title(c, L"Christmas folders",
              L"Pick a design for your desktop folders. You can put the originals back at any time.");
        for (int i = 0; i < 6; i++) {
            float x = 222 + i % 3 * 237.f, y = 120 + i / 3 * 196.f;
            R r = box(x, y, 226, 184);
            c.rect(r, hover(FolderBase + i) ? 0x573129 : card, .74f, 14);
            c.border(r, cfg.theme == i ? red : gold, cfg.theme == i ? 1.f : .19f, 14, 1.7f);
            c.image(Assets::Folder + i, box(x + 46, y + 6, 133, 133));
            c.text(themes[i], box(x, y + 138, 226, 34), 15, cream, 600, 0, 1);
            add(FolderBase + i, r, themes[i]);
        }
        button(c, FolderBase + 6, box(222, 528, 188, 42), themes[6], cfg.theme == 6, 0xe8b1);
        button(c, Decorate, box(695, 528, 226, 42),
               cfg.decorated ? L"Restore original icons" : L"Decorate folders", true, 0x10002);
        c.text(L"Changes apply to folders in your Windows Desktop directory.", box(223, 577, 690, 30), 12.5f,
               soft);
    }
    void paperPage(Canvas& c) {
        int choice = wallpapers.selection;
        title(c, L"Wallpapers", L"Ten scenes for quiet evenings, snowy days and slow mornings.");
        c.image(Assets::Wall + choice, box(222, 112, 701, 296), 1, true, 12);
        c.rect(box(235, 349, 674, 47), 0x180f18, .76f, 8);
        c.text(walls[choice], box(251, 349, 414, 47), 19, cream, 700, 1);
        bool local = fs::exists(Assets::original(choice));
        c.text(local         ? L"Local original"
               : choice < 3  ? L"Preview  ·  2560 × 1440"
               : choice == 3 ? L"Preview  ·  1120 × 630"
                             : L"Preview  ·  960 × 540",
               box(667, 349, 225, 47), 12.8f, cream, 500, 0, 2);
        for (int i = 0; i < 10; i++) {
            auto r = box(222 + 142.f * (i % 5), 424 + 69.f * (i / 5), 133, 60);
            c.image(Assets::Wall + i, r, 1, true, 7);
            if (choice == i || hover(PaperBase + i))
                c.border(r, choice == i ? red : gold, 1, 7, 2.5f);
            add(PaperBase + i, r, walls[i]);
        }
        button(c, Display, box(222, 568, 182, 40), wallpapers.target(), false, 0xe7f4);
        button(c, SetPaper, box(700, 568, 222, 40), L"Set as wallpaper", true, 0xeb9f);
    }
    void settingsPage(Canvas& c) {
        title(c, L"Settings", L"Your preferences are saved on this computer.");
        slider(c, Density, 225, 123, 310, L"Particle density", cfg.density, 5, 1000);
        slider(c, Amount, 225, 187, 310, L"Snow depth", cfg.amount, 0, 300);
        slider(c, Volume, 225, 251, 310, L"Master volume", cfg.volume);
        slider(c, Ambience, 225, 315, 310, L"Ambience & fire", cfg.ambience);
        slider(c, Effects, 225, 379, 310, L"Sound effects", cfg.effects);
        struct Setting {
            int id;
            const wchar_t* name;
            bool on;
        };
        Setting switches[] = {{AutoPlow, L"Nightly snowplough", cfg.scheduled},
                              {Flyby, L"Surprise visits from Santa", cfg.spontaneous},
                              {Power, L"Low power mode", cfg.saver},
                              {Dnd, L"Pause for Do Not Disturb", cfg.focus},
                              {Remote, L"Pause in Remote Desktop", cfg.remote},
                              {Share, L"Hide effects from capture", cfg.capture},
                              {Startup, L"Start with Windows", cfg.autostart},
                              {Keys, L"Global shortcuts", cfg.allowKeys}};
        for (int i = 0; i < 8; i++) {
            float y = 122 + i * 45.f;
            auto& a = switches[i];
            c.text(a.name, box(582, y, 286, 29), 13.5f, cream, 550);
            toggle(c, a.id, 877, y + 3, a.on, a.name);
        }
        c.line(223, 481, 920, 481, gold, 1, .24f);
        c.text(L"Plough time", box(225, 499, 150, 29), 14, cream, 600);
        button(c, Hour, box(225, 539, 76, 37), format(L"{:02} h", cfg.hour));
        button(c, Minute, box(311, 539, 76, 37), format(L"{:02} m", cfg.minute));
        c.text(L"Click to advance local time", box(225, 580, 315, 28), 12, soft);
        c.text(L"Show or pause effects", box(578, 499, 284, 29), 14, cream, 600);
        button(c, KeyChoice, box(578, 539, 174, 37), wstring(L"Ctrl + Alt + ") + wchar_t(cfg.hotkey));
        c.text(L"Ctrl + Alt + P sends the plough", box(578, 580, 340, 28), 12, soft);
    }
    void menu(Canvas& c) {
        c.image(Assets::Folder + 5, box(17, 12, 44, 44));
        c.text(L"CozyWindows", box(71, 12, 190, 43), 20, cream, 700, 1);
        c.icon(0xe8a7, box(284, 13, 35, 41), 16, hover(GoLarge) ? cream : gold);
        add(GoLarge, box(10, 9, 314, 49), L"Open CozyWindows");
        struct Row {
            int id, glyph;
            wstring name;
            bool on = false;
        };
        Row rows[] = {
            {Toys, 0x10000, L"Winter Toys"},
            {Plow, 0xe804, L"Send the snowplough"},
            {Drive, 0xe7c9, L"Drive the snowplough", scene && scene->drive},
            {Call, 0x10001, L"Call Santa"},
            {Bury, 0x10000, L"Bury my desktop in snow"},
            {Freeze, 0x10000, L"Freeze the screen", scene && scene->ice.active()},
            {Fire, 0x10003, L"Light the fireplace", cfg.fire},
            {Lights, 0xe706, L"Christmas light show", cfg.lights},
            {Sky, 0xe753, L"Weather"},
            {Christmas, 0x10002, L"Christmas folders"},
            {Papers, 0xeb9f, L"Wallpapers"},
            {Focus, 0xe708, L"Focus", cfg.quiet},
            {Awake, 0xe706, L"Keep Awake", awake},
            {Preferences, 0xe713, L"Settings"},
            {Pause, cfg.enabled ? 0xe769 : 0xe768, cfg.enabled ? L"Pause effects" : L"Resume effects"},
            {Quit, 0xe711, L"Quit CozyWindows"}};
        if (scene && scene->hunt >= 0)
            rows[2] = {Yeti, 0x10007, L"Send him home", true};
        for (int i = 0; i < 16; i++) {
            float y = 65 + i * 32.5f + (i >= 8 ? 8 : 0) + (i >= 14 ? 8 : 0);
            auto& a = rows[i];
            auto r = box(9, y, 318, 32);
            if (i == 8 || i == 14 || !i)
                c.line(18, y - 4, 318, y - 4, gold, 1, .2f);
            if (hover(a.id))
                c.wash(r, 0xe81c43, 0xbe0a2b, 1, 7);
            c.icon(a.glyph, box(16, y, 33, 32), 15, hover(a.id) ? cream : gold);
            c.text(a.name, box(54, y, 245, 32), 13.5f, cream, 550);
            if (a.on || a.id <= Preferences)
                c.icon(a.on ? 0xe73e : 0xe76c, box(289, y, 28, 32), 12, cream);
            add(a.id, r, a.name);
        }
    }
    void paint(Canvas& c) {
        items.clear();
        c.wash({0, 0, width(), height()}, 0x321613, 0x1e0e10);
        c.glow(width(), 8, width() * .72f, height() * .61f, 0x994832, .15f);
        if (compact)
            menu(c);
        else {
            side(c);
            switch (page) {
            case Home:
                homePage(c);
                break;
            case Toys:
                toyPage(c);
                break;
            case Sky:
                weatherPage(c);
                break;
            case Christmas:
                christmasPage(c);
                break;
            case Papers:
                paperPage(c);
                break;
            case Preferences:
                settingsPage(c);
                break;
            }
        }
        if (keyboard)
            if (auto it = find(keyboard))
                c.border(inset(it->r, -2), gold, 1, 8, 1.8f);
        if (!note.empty() && expire > GetTickCount64()) {
            auto r = box(compact ? 8.f : 260.f, height() - 56, compact ? 320.f : 585.f, 42);
            c.rect(r, 0xffefd7, .99f, 10);
            c.text(note, inset(r, 3), 13, 0x321518, 650, 0, 1, 1, true);
        }
    }
    void render() {
        if (!window) {
            RECT r;
            GetClientRect(hwnd, &r);
            auto prop = D2D1::RenderTargetProperties();
            prop.dpiX = prop.dpiY = 96 * scale;
            check(gfx.factory->CreateHwndRenderTarget(
                prop, D2D1::HwndRenderTargetProperties(hwnd, {UINT(r.right), UINT(r.bottom)}), &window));
            view.bind(window.Get());
        }
        window->BeginDraw();
        paint(view);
        if (FAILED(window->EndDraw())) {
            view = {};
            window.Reset();
        }
    }
    void show(bool small, int newPage, bool activate = true) {
        compact = small;
        page = newPage;
        hot = keyboard = pressed = drag = 0;
        note.clear();
        items.clear();
        POINT point;
        GetCursorPos(&point);
        HMONITOR mon = MonitorFromPoint(point, MONITOR_DEFAULTTONEAREST);
        MONITORINFO m{sizeof m};
        GetMonitorInfo(mon, &m);
        RECT r = m.rcWork;
        UINT dpi = 96, dy = 96;
        GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpi, &dy);
        scale = min({dpi / 96.f, (r.bottom - r.top - 15) / height(), (r.right - r.left - 15) / width()});
        int w = int(width() * scale), h = int(height() * scale);
        int x = compact ? clamp(int(point.x) - w + 28, int(r.left) + 5, int(r.right) - w - 5)
                        : int(r.left + r.right - w) / 2;
        int y = compact ? clamp(int(point.y) - h, int(r.top) + 5, int(r.bottom) - h - 5)
                        : int(r.top + r.bottom - h) / 2;
        view = {};
        window.Reset();
        SetWindowPos(hwnd, small ? HWND_TOPMOST : HWND_NOTOPMOST, x, y, w, h, SWP_NOACTIVATE);
        placeEdit();
        ShowWindow(hwnd, activate ? SW_SHOWNORMAL : SW_SHOWNOACTIVATE);
        if (activate) {
            SetForegroundWindow(hwnd);
            SetFocus(hwnd);
        }
        redraw();
        WindowTracker::dirty = true;
    }
    void placeEdit() {
        bool visible = !compact && page == Sky;
        if (!edit)
            return;
        if (visible) {
            SetWindowText(edit, cfg.city.c_str());
            SendMessage(edit, EM_LIMITTEXT, 80, 0);
            if (editFont)
                DeleteObject(editFont);
            editFont = CreateFont(-int(17 * scale), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                  CLEARTYPE_QUALITY, 0, L"Segoe UI");
            SendMessage(edit, WM_SETFONT, (WPARAM)editFont, TRUE);
            SetWindowPos(edit, HWND_TOP, int(234 * scale), int(521 * scale), int(500 * scale),
                         int(25 * scale), SWP_NOACTIVATE);
        }
        ShowWindow(edit, visible ? SW_SHOWNA : SW_HIDE);
    }
    void hide() {
        ShowWindow(hwnd, SW_HIDE);
        WindowTracker::dirty = true;
    }
    void slide(P p) {
        auto it = find(drag);
        if (!it || !it->value)
            return;
        *it->value =
            it->lo + int(.5f + (it->hi - it->lo) * unit((p.x - it->r.left) / (it->r.right - it->r.left)));
        redraw();
    }
    void key(WPARAM k) {
        if (k == VK_ESCAPE) {
            hide();
            return;
        }
        if (items.empty())
            return;
        if (auto a = find(keyboard); a && a->value && (k == VK_LEFT || k == VK_RIGHT)) {
            *a->value = clamp(*a->value + (k == VK_LEFT ? -1 : 1), a->lo, a->hi);
            action(a->id);
            redraw();
            return;
        }
        if (k == VK_RETURN || k == VK_SPACE) {
            if (keyboard)
                action(keyboard);
            return;
        }
        if (k == VK_TAB || k == VK_DOWN || k == VK_UP || k == VK_LEFT || k == VK_RIGHT) {
            int d = (k == VK_UP || k == VK_LEFT || (k == VK_TAB && GetKeyState(VK_SHIFT) < 0)) ? -1 : 1;
            int n = (int)items.size(), i = d > 0 ? -1 : 0;
            for (int j = 0; j < n; j++)
                if (items[j].id == keyboard)
                    i = j;
            keyboard = items[(i + d + n) % n].id;
            if (keyboard == ToggleFollow && GetFocus() != edit && !compact && page == Sky)
                SetFocus(edit);
            if (auto it = find(keyboard)) {
                SetWindowText(hwnd, (L"CozyWindows  ·  " + it->name).c_str());
                NotifyWinEvent(EVENT_OBJECT_FOCUS, hwnd, OBJID_CLIENT, LONG(it - items.data() + 1));
            }
            redraw();
        }
    }
    void mouseMove(P p) {
        if (drag) {
            slide(p);
            return;
        }
        int nextHot = hit(p);
        if (hot != nextHot) {
            hot = nextHot;
            keyboard = 0;
            redraw();
            if (auto it = find(hot); it && tooltip) {
                TOOLINFO ti{sizeof ti};
                ti.hwnd = hwnd;
                ti.uId = 1;
                ti.lpszText = it->name.data();
                SendMessage(tooltip, TTM_UPDATETIPTEXT, 0, (LPARAM)&ti);
            }
        }
        SetCursor(LoadCursor(nullptr, hot ? IDC_HAND : IDC_ARROW));
    }
    void click(P p, bool down) {
        if (down) {
            pressed = hit(p);
            SetFocus(hwnd);
            SetCapture(hwnd);
            if (auto it = find(pressed); it && it->value) {
                drag = pressed;
                slide(p);
            }
        } else {
            int id = drag ? drag : (pressed == hit(p) ? pressed : 0);
            pressed = drag = 0;
            ReleaseCapture();
            if (id)
                action(id);
        }
    }
};
