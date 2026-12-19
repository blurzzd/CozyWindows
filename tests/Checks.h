#pragma once
// Run with --self-test. All files and test folders stay in build/.
struct Proof : Canvas {
    ComPtr<IWICBitmap> bmp;
    int w, h;
    Proof(int width, int height) : w(width), h(height) {
        check(gfx.wic->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bmp));
        ComPtr<ID2D1RenderTarget> t;
        check(gfx.factory->CreateWicBitmapRenderTarget(
            bmp.Get(), D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE), &t));
        bind(t.Get());
        rt->BeginDraw();
        rt->Clear(color(0x1e0e10));
    }
    void save(wstring file) {
        check(rt->EndDraw());
        ComPtr<IWICStream> stream;
        check(gfx.wic->CreateStream(&stream));
        check(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE));
        ComPtr<IWICBitmapEncoder> enc;
        check(gfx.wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc));
        check(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache));
        ComPtr<IWICBitmapFrameEncode> frame;
        check(enc->CreateNewFrame(&frame, nullptr));
        check(frame->Initialize(nullptr));
        check(frame->SetSize(w, h));
        auto fmt = GUID_WICPixelFormat32bppBGRA;
        check(frame->SetPixelFormat(&fmt));
        check(frame->WriteSource(bmp.Get(), nullptr));
        check(frame->Commit());
        check(enc->Commit());
    }
};
int checks() {
    fs::create_directories(L"build/proofs");
    ofstream log("build/tests.txt");
    int count = 0;
    auto require = [&](bool v, string s) {
        log << (v ? "PASS " : "FAIL ") << s << endl;
        if (!v)
            throw runtime_error(s);
        count++;
    };
    home = fs::absolute(L"build") / format(L"check-{}", GetTickCount64());
    Monitor m{nullptr, {0, 0, 1440, 900}, {0, 0, 1440, 852}, 1, 1440, 900};
    WindowTracker tr;
    tr.windows = {{1000, {250, 270, 960, 640}}, {1001, {180, 370, 1280, 775}}};
    CharacterSystem s(m);
    s.sync(tr.project(m));
    require(!s.banks.at(1001).visible(800) && s.banks.at(1001).visible(990),
            "front window occludes the rear roof");
    require(s.at(333, 0, 900)->key == 1000, "nearest roof intercepts a crossing flake");
    require(s.at(1200, 0, 900)->key == 1001, "visible part of second window catches flakes");
    auto& roof = s.banks.at(1000);
    float d = roof.depth[18];
    tr.windows[0].r.left += 3;
    tr.windows[0].r.right += 3;
    s.time += .05f;
    s.sync(tr.project(m));
    require(roof.depth[18] == d && s.debris.empty(), "slow drag carries snow");
    tr.windows[0].r.left += 152;
    tr.windows[0].r.right += 152;
    s.time += .05f;
    s.sync(tr.project(m));
    require(roof.depth[18] < d * .2f && s.debris.size() > 35, "fast drag releases clumps");
    cfg.active = false;
    for (int i = 0; i < 45; i++)
        s.tick(.016f, 1, {}, {}, false);
    require(any_of(s.debris.begin(), s.debris.end(), [](auto& v) { return v.bounce == 1; }),
            "clump bounces on lower window");
    float x = 210, bottom = s.banks.at(Bar).top(x);
    s.down({x, bottom}, true, false);
    s.mouse = {x, bottom};
    s.pointer({x + 75, bottom}, .016f, false);
    require(s.holding && s.held.r > 6, "Alt sweep collects real snow");
    s.up({x + 75, bottom});
    s.characters(.02f);
    require(!s.stacks.empty() && s.stacks[0].key == Bar, "snowball rests on taskbar");
    for (int j = 0; j < 2; j++) {
        auto b = s.stacks[0];
        s.held = {b.x, b.y, 10};
        s.holding = true;
        s.up({b.x, b.y - b.height()});
        require(b.n + 1 == s.stacks[0].n && (j == 1) == (s.hunt >= 0),
                "stack " + to_string(j + 2) + " and yeti trigger");
    }
    for (int i = 0; i < 150; i++)
        s.characters(.016f);
    require(s.roar > 0, "rope descent, approach and roar");
    for (int i = 0; i < 3; i++)
        s.down({s.yx, s.yy - 30}, false, false);
    require(s.hits == 3 && s.homeTimer > 0, "three hits send the yeti home");
    for (int i = 0; i < 130; i++)
        s.characters(.016f);
    require(s.hunt < 0, "rope exit completes");
    s.santa();
    for (int i = 0; i < 630; i++)
        s.characters(.016f);
    require(s.giftKey && s.giftY > 0, "Santa gift lands");
    s.down({s.dropX, s.giftY - 10}, false, false);
    require(s.reward > 0 && !s.message.empty(), "click opens gift");
    s.plough();
    for (int i = 0; i < 1250; i++)
        s.characters(.016f);
    require(s.ploughTime < 0 && s.banks.at(Bar).depth[110] == 0 && s.banks.at(Ground).depth[110] == 0,
            "plough clears both lanes");
    s.blizzard();
    for (int i = 0; i < 960; i++)
        s.characters(.016f);
    require(s.bury < 0, "burial rescue completes");
    s.ice.freeze();
    s.ice.melt({100, 250});
    s.ice.update(.7f);
    require(!s.ice.active(), "ice thaws");
    cfg.active = true;
    for (int k = 0; k < WeatherCount; k++) {
        cfg.sky = k;
        for (int j = 0; j < 5; j++)
            s.tick(.016f, 1, {}, {}, false);
        require(s.flakes.size() > 0 && s.sky == k, "weather " + utf8(skies[k]));
    }
    require(WeatherService::fromCode(75) == Heavy && WeatherService::fromCode(95) == Storm &&
                WeatherService::fromCode(63) == Rain,
            "forecast code mapping");
    cfg.city = L"Żywiec";
    cfg.sky = Heavy;
    cfg.save();
    Settings read;
    read.load();
    require(read.city == cfg.city && read.sky == Heavy, "settings round trip with Unicode");
    auto folder = home / L"Holiday test";
    fs::create_directories(folder);
    auto ini = folder / L"desktop.ini";
    string original = "[.ShellClassInfo]\r\nInfoTip=Original\r\n";
    atomicWrite(ini, original);
    require(folders.change(folder, 1) && readFile(ini).find("IconResource") != string::npos,
            "decorate temporary folder");
    require(folders.change(folder, -1) && readFile(ini) == original,
            "restore preexisting metadata byte for byte");
    fs::remove(ini);
    require(folders.change(folder, 5) && folders.change(folder, -1) && !fs::exists(ini),
            "restore bare folder");
    require(folders.change(folder, 3), "reapply theme");
    auto expected = readFile(ini);
    atomicWrite(ini, expected + "[User Edit]\r\n");
    require(!folders.change(folder, -1) && readFile(ini).ends_with("[User Edit]\r\n"),
            "do not overwrite user changes");
    atomicWrite(ini, expected);
    folders.change(folder, -1);
    cfg = Settings{};
    TrayUI ui;
    ui.scene = &s;
    for (int page = Home; page <= Preferences; page++) {
        ui.page = page;
        Proof c(952, 634);
        ui.paint(c);
        require(!ui.items.empty(), "panel " + to_string(page));
        c.save(format(L"build/proofs/page-{}.png", page));
    }
    ui.compact = true;
    Proof menu(336, 614);
    ui.paint(menu);
    menu.save(L"build/proofs/menu.png");
    cfg.fire = true;
    cfg.lights = true;
    cfg.sky = Snow;
    cfg.density = 170;
    CharacterSystem art(m);
    art.sync({{1000, Kind::Window, 244, 154, 952, {{0.f, 952.f}}},
              {Bar, Kind::Taskbar, 0, 852, 1440, {{0.f, 1440.f}}},
              {Ground, Kind::Floor, 0, 900, 1440, {{0.f, 1440.f}}}});
    for (int i = 0; i < 350; i++)
        art.tick(.016f, 15, {}, {}, false);
    art.stacks.push_back({583, 843, 16, 0, 0, 3, Bar, 583, 1});
    art.hunt = 3;
    art.yx = 517;
    art.yy = 844;
    art.rope = 366;
    art.targetY = 844;
    art.roar = .83f;
    art.ploughTime = 1;
    art.py = 154;
    art.px = 336;
    art.santaTime = 6.8f;
    art.dropX = 716;
    art.giftY = 149;
    ui.scene = &art;
    ui.compact = false;
    ui.page = Toys;
    Proof shot(1440, 900);
    shot.image(Assets::Wall + 4, {0, 0, 1440, 900});
    shot.rect({0, 852, 1440, 900}, 0x100b1b, .8f);
    shot.transform(Mat::Translation(244, 154));
    ui.paint(shot);
    shot.transform(Mat::Identity());
    art.draw(shot);
    shot.save(L"build/proofs/winter.png");
    Proof ice(640, 360);
    ice.image(Assets::Wall, {0, 0, 640, 360});
    Ice frost;
    frost.freeze();
    frost.update(2);
    for (int j = 80; j < 510; j += 3)
        frost.scratches.push_back({float(j), 200 + 52 * sinf(j * .013f)});
    frost.render(ice, 640, 360);
    ice.save(L"build/proofs/frost.png");
    // Exercise the real HWND path without showing UI or changing system settings.
    cfg = Settings{};
    Application native;
    native.smoke = true;
    native.start(true);
    auto& u = native.ui;
    SetWindowPos(native.main, nullptr, 0, 0, 952, 634, SWP_NOACTIVATE | SWP_NOZORDER);
    u.render();
    require(u.find(Toys) != nullptr, "native window renders navigation targets");
    PanelAccessibility reader(native.main, &u);
    long n = 0;
    reader.get_accChildCount(&n);
    require(n == long(u.items.size()) && n > 8, "accessible children match panel controls");
    u.key(VK_TAB);
    u.key(VK_DOWN);
    u.key(VK_RETURN);
    require(u.page == Toys, "keyboard opens Winter Toys");
    u.render();
    auto& a = native.current();
    a.sync(tr.project(m));
    for (int id :
         {Drive, Fight, Icicles, WriteSnow, Blower, Freeze, Fire, Lights, Beat, Call, Bury, Yeti, Plow})
        native.choose(id);
    require(cfg.fire && cfg.lights && cfg.beat && cfg.blower && cfg.icicles && a.santaTime == 0 &&
                a.hunt >= 0,
            "native toy dispatch");
    native.choose(Reset);
    require(a.stacks.empty() && a.bury < 0 && !a.drive && !a.write, "reset releases active tools");
    native.choose(Preferences);
    u.render();
    require(u.find(Volume) && u.find(Amount) && u.find(Startup), "settings controls present");
    native.choose(Sky);
    u.render();
    require(u.find(WeatherBase + Clear) && u.find(Search), "weather controls present");
    native.choose(WeatherBase + Snow);
    a.overnight(601);
    a.characters(.03f);
    require(a.asleep && a.bury >= 0, "idle snow day starts");
    a.overnight(.25f);
    require(!a.asleep && a.bury == 6, "input after idle starts the rescue");
    native.choose(Pause);
    require(!cfg.enabled, "pause releases the desktop");
    log << count << " checks passed" << endl;
    return 0;
}
