#pragma once
#include "Characters.h"
struct Ice {
    ComPtr<ID2D1BitmapRenderTarget> sheet;
    ComPtr<ID2D1Bitmap> bitmap;
    float age = -1, thaw = 0;
    P origin{};
    vector<P> scratches;
    bool active() const { return age >= 0; }
    void freeze() {
        sheet.Reset();
        bitmap.Reset();
        age = 0;
        thaw = 0;
        scratches.clear();
        sound.play(Crack);
    }
    void melt(P p) {
        if (active() && !thaw) {
            origin = p;
            thaw = .001f;
            sound.play(Crack);
        }
    }
    void update(float dt) {
        if (!active())
            return;
        age += dt;
        if (thaw && (thaw += dt) > .65f) {
            age = -1;
            bitmap.Reset();
            sheet.Reset();
        }
    }
    void render(Canvas& c, float w, float h) {
        if (!active())
            return;
        if (!sheet) {
            check(c.rt->CreateCompatibleRenderTarget({w, h}, &sheet));
            Canvas g;
            g.bind(sheet.Get());
            g.rt->BeginDraw();
            g.rt->Clear(color(0, 0));
            g.wash({0, 0, w, h}, 0xd8eaff, 0xacc7ef, .88f);
            for (int j = 0; j < 90; j++)
                g.glow(rnd(0, w), rnd(0, h), rnd(60, 280), rnd(60, 220), 0xf3fbff, rnd(.04f, .31f));
            for (int j = 0; j < 6800; j++)
                g.circle(rnd(0, w), rnd(0, h), rnd(.22f, 1.3f), 0xffffff, rnd(.12f, .72f));
            for (int j = 0; j < 260; j++) {
                float x = rnd(0, w), y = rnd(0, h), r = rnd(3, 10);
                if (j < 130) {
                    r = rnd(23, 110);
                    if (j % 2)
                        x = j % 4 == 1 ? 0 : w;
                    else
                        y = j % 4 ? 0 : h;
                }
                for (int k = 0; k < 6; k++) {
                    float a = pi * k / 3 + j * .78f, dx = cosf(a), dy = sinf(a);
                    g.line(x, y, x + r * dx, y + r * dy, 0xffffff, 1.15f, .72f);
                    for (float v = 5; v < r * .9f; v += 5)
                        for (float side : {-1.f, 1.f}) {
                            float u = x + v * dx, z = y + v * dy, len = min(v, r - v) * .58f;
                            g.line(u, z, u + len * (dx + dy * side), z + len * (dy - dx * side), 0xfaffff,
                                   .85f, .73f);
                        }
                }
            }
            check(g.rt->EndDraw());
            check(sheet->GetBitmap(&bitmap));
        }
        if (!scratches.empty()) {
            sheet->BeginDraw();
            for (auto p : scratches)
                for (int j = -5; j <= 5; j++) {
                    float u = sqrtf(float(36 - j * j)) * 4;
                    sheet->PushAxisAlignedClip(box(p.x - u, p.y + j * 4, 2 * u, 4),
                                               D2D1_ANTIALIAS_MODE_ALIASED);
                    sheet->Clear(color(0, 0));
                    sheet->PopAxisAlignedClip();
                }
            check(sheet->EndDraw());
            scratches.clear();
        }
        c.rt->DrawBitmap(bitmap.Get(), {0, 0, w, h}, smooth(age) * (1 - smooth(thaw / .65f)));
        if (thaw) {
            for (int i = 0; i < 17; i++) {
                P last = origin;
                for (int j = 1; j <= 20; j++) {
                    float ang = i * 2 * pi / 17 + .064f * sinf(j * 3.35f + i * 8.15f),
                          d = j * 94 * unit(thaw * 4);
                    P pt{origin.x + cosf(ang) * d, origin.y + sinf(ang) * d};
                    c.line(last.x, last.y, pt.x, pt.y, 0xffffff, 1.5f, unit(1.3f - thaw * 2));
                    last = pt;
                }
            }
        }
    }
};
struct Stack {
    float x, y, r, vy = 0, vx = 0;
    int n = 1;
    Key key = 0;
    float offset = 0, age = 0;
    float height() const { return n == 1 ? r * 2 : n == 2 ? r * 3.15f : r * 4.6f; }
    R bounds() const { return {x - r - 3, y - height() - 3, x + r + 3, y + 3}; }
};
struct CharacterSystem : ParticleEngine {
    using ParticleEngine::ParticleEngine;
    Ice ice;
    vector<Stack> stacks;
    struct Trail {
        P pos;
        float life;
    };
    vector<Trail> ink;
    P mouse{-100, -100}, last{-100, -100};
    bool fight = false, write = false, drive = false, holding = false, dig = false, asleep = false;
    Stack held{};
    float hunt = -1, rope = 0, yx = 0, yy = 0, hit = 0, roar = 0, stride = 0, homeTimer = 0, targetY = 0,
          nextAttack = 0;
    int hits = 0, dir = 1;
    float santaTime = -1, dropX = 0, giftY = -1, giftV = 0, reward = 0, flyAt = rnd(900, 2300), giftAge = 0;
    Key giftKey = 0;
    float giftOffset = 0;
    wstring message;
    float fightTime = 0;
    float ploughTime = -1, px = 0, py = 0, bury = -1, park = 0;
    int lane = 0, ploughDir = 1;
    bool moving() const { return drive || ploughTime >= 0 || (bury > 6); }
    float flyX() const { return -260 + (w + 420) * (santaTime / 9); }
    float flyY() const {
        return 82 + (.48f * h - 82) * (1 - sinf(pi * unit(santaTime / 9))) + 9 * sinf(santaTime * 4);
    }
    void santa() {
        santaTime = 0;
        giftY = -1;
        reward = 0;
        giftKey = 0;
        giftAge = 0;
        dropX = w * rnd(.25f, .76f);
        sound.play(Bell);
        vector<float> choices;
        for (auto& [key, b] : banks)
            if (b.kind == Kind::Window && b.y > 128)
                for (auto [l, r] : b.spans)
                    if (r - l > 60)
                        choices.push_back(b.x + rnd(l + 28, r - 28));
        if (!choices.empty())
            dropX = choices[rng() % choices.size()];
    }
    void plough() {
        ploughTime = 0;
        lane = 0;
        ploughDir = 1;
        px = -75;
        py = ground;
        drive = false;
        park = 0;
    }
    void blizzard() {
        bury = 0;
        ploughTime = -1;
        drive = false;
        clear();
    }
    void dismiss() {
        if (hunt >= 0 && !homeTimer) {
            homeTimer = .001f;
            roar = 0;
            sound.play(Chime, .36f);
        }
    }
    void cancel() {
        dismiss();
        ice.melt(mouse);
        drive = write = fight = holding = dig = asleep = false;
        ploughTime = bury = -1;
        ink.clear();
    }
    void overnight(float seconds) {
        if (asleep) {
            if (seconds < 2 || !cfg.active || cfg.sky > Heavy || !cfg.amount) {
                asleep = false;
                bury = 6;
            } else
                bury = min(5.9f, bury);
        } else if (seconds >= 600 && bury < 0 && cfg.active && cfg.sky <= Heavy && cfg.amount && !moving() &&
                   !reduced) {
            blizzard();
            asleep = true;
        }
    }
    void summon(Stack& b) {
        if (hunt >= 0)
            return;
        hunt = 0;
        rope = clamp(b.x + (b.x > w * .5f ? -145 : 145), 60.f, w - 60);
        yx = rope;
        yy = -20;
        targetY = b.y;
        hits = 0;
        hit = roar = homeTimer = 0;
        nextAttack = 2.05f;
    }
    void sample() {
        auto b = at(w * .48f, 110, h + 2);
        if (!b)
            return;
        stacks.push_back({w * .48f, b->top(w * .48f), 15, 0, 0, 3, b->key, w * .48f - b->x});
        summon(stacks.back());
        sound.play(Chime);
    }
    void shatter(Stack b) {
        burst(b.x, b.y - b.r, 34, 0xf6fdff, 140);
        sound.play(Hit);
        for (int i = 0; i < b.n; i++)
            stacks.push_back(
                {b.x, b.y - i * b.r * 1.6f, b.r * (1 - .12f * i), rnd(-245, -128), rnd(-215, 215)});
    }
    R yetiBox() const { return box(yx - 48, yy - 117, 96, 118); }
    R giftBox() const { return box(dropX - 19, giftY - 39, 38, 43); }
    template <class F> void icicleRects(F fn) {
        if (cfg.icicles)
            for (auto& [id, b] : banks)
                for (int i = 0; i < int(b.ice.size()); i++) {
                    float x = b.x + i * 71 + 32;
                    if (b.ice[i] > 4 && b.visible(x))
                        fn(box(x - 5, b.y, 28, b.ice[i]), b.ice[i]);
                }
    }
    vector<R> targets(bool alt) {
        vector<R> v;
        if (ice.active() || write || holding || dig) {
            v.push_back({0, 0, w, ground});
            return v;
        }
        if (hunt >= 0 && !homeTimer)
            v.push_back(yetiBox());
        if (giftY > 0 && giftKey)
            v.push_back(giftBox());
        for (auto& b : stacks)
            if (b.key && banks.contains(b.key) && banks.at(b.key).visible(b.x))
                v.push_back(b.bounds());
        icicleRects([&](R r, float&) { v.push_back(r); });
        if (alt)
            for (auto& [id, b] : banks)
                for (auto [a, z] : b.spans) {
                    float d = *max_element(b.depth.begin(), b.depth.end());
                    if (d > .5f)
                        v.push_back({b.x + a, b.y - d - 5, b.x + z, b.y + 1});
                }
        return v;
    }
    void down(P p, bool alt, bool dbl) {
        if (ice.active()) {
            if (dbl)
                ice.melt(p);
            return;
        }
        if (write) {
            dig = true;
            return;
        }
        if (hunt >= 0 && !homeTimer && inside(yetiBox(), p)) {
            hit = .38f;
            sound.play(Hit);
            burst(p.x, p.y, 14, 0xffdc57);
            if (++hits >= 3)
                dismiss();
            return;
        }
        if (giftKey && giftY > 0 && inside(giftBox(), p)) {
            static const wchar_t* gifts[] = {L"One extra snow day!", L"Time for hot chocolate.",
                                             L"A little light for your evening.",
                                             L"Warm socks, just your size."};
            message = gifts[rng() % size(gifts)];
            reward = 4;
            giftKey = 0;
            burst(dropX, giftY - 19, 64, 0xffdb62, 185);
            sound.play(Gift);
            return;
        }
        for (size_t i = 0; i < stacks.size(); i++)
            if (inside(stacks[i].bounds(), p)) {
                held = stacks[i];
                stacks.erase(stacks.begin() + i);
                holding = true;
                held.key = 0;
                return;
            }
        icicleRects([&](R r, float& d) {
            if (inside(r, p)) {
                d = 0;
                burst(p.x, p.y, 20, 0xa7deff);
                sound.play(Crack, .37f);
            }
        });
        if (alt && drift(p, 8)) {
            holding = true;
            held = {p.x, p.y, 6};
        }
    }
    void up(P p) {
        dig = false;
        if (!holding)
            return;
        holding = false;
        if (held.n == 1)
            for (auto& b : stacks) {
                if (b.n >= 3 || !b.key || abs(b.x - p.x) > b.r + held.r ||
                    abs(p.y - (b.y - b.height())) > held.r * 2.7f + 9)
                    continue;
                b.n++;
                b.r = max(b.r, held.r);
                b.age = 0;
                if (b.n == 3) {
                    sound.play(Chime);
                    burst(b.x, b.y - b.height(), 30, 0xffdf8f);
                    summon(b);
                } else
                    sound.play(Puff);
                return;
            }
        held.x = clamp(p.x, held.r, w - held.r);
        held.y = min(p.y + held.r, h);
        held.vy = 0;
        // The last sweep may have removed all of the snow under the cursor.
        // Sweep from above the release point to avoid tunnelling through the bare sill.
        if (auto b = at(held.x, p.y - held.r - 10, held.y + 7))
            held.y = b->top(held.x) - .5f;
        if (held.n == 3 && abs(held.vx) > 580) {
            shatter(held);
            return;
        }
        held.vx = clamp(held.vx * .12f, -150.f, 150.f);
        stacks.push_back(held);
        sound.play(Puff);
    }
    void pointer(P p, float dt, bool shift) {
        last = mouse;
        mouse = p;
        float moved = dist(last, p);
        if (moved > 1 && (ice.active() || dig || holding) && p.x >= 0 && p.x < w && p.y >= 0 && p.y < h) {
            int n = clamp(int(ceilf(moved / 4)), 1, 100);
            for (int j = 1; j <= n; j++) {
                float k = float(j) / n;
                P pt{lerp(last.x, p.x, k), lerp(last.y, p.y, k)};
                if (ice.active())
                    ice.scratches.push_back(pt);
                else if (dig) {
                    ink.push_back({pt, 7});
                    if (auto b = drift(pt, 8))
                        b->take(pt.x, 5, 7);
                } else if (held.n == 1)
                    if (auto b = drift(pt, 8)) {
                        float mass = b->take(pt.x, held.r, 5);
                        held.r = min(28.f, sqrtf(held.r * held.r + mass * .28f));
                    }
            }
            if (ice.active())
                sound.play(Scrape, .45f);
        }
        if (holding) {
            held.x = p.x;
            held.y = p.y + held.r;
            held.vx = lerp(held.vx, (p.x - last.x) / max(.006f, dt), .42f);
        }
        if (cfg.icicles && moved > 22 && !ice.active() && !dig && !holding) {
            icicleRects([&](R r, float& d) {
                if (inside(r, p)) {
                    d = 0;
                    burst(p.x, p.y, 14, 0xb7e5ff);
                    sound.play(Crack, .27f);
                }
            });
        }
    }
    void characters(float dt) {
        ice.update(dt);
        erase_if(ink, [&](Trail& a) { return (a.life -= dt) <= 0; });
        for (auto& b : stacks) {
            b.age += dt;
            if (b.key && banks.contains(b.key)) {
                auto& roof = banks.at(b.key);
                b.x = roof.x + b.offset;
                b.y = roof.top(b.x);
                if (b.offset < roof.w && roof.cooldown == 0)
                    continue;
            }
            b.key = 0;
            b.x += b.vx * dt;
            b.vy += 580 * dt;
            if (auto roof = at(b.x, b.y - 1, b.y + b.vy * dt + 1); roof && b.vy >= 0) {
                b.y = roof->top(b.x);
                b.key = roof->key;
                b.offset = b.x - roof->x;
                b.vx = b.vy = 0;
            } else
                b.y += b.vy * dt;
        }
        erase_if(stacks, [&](auto& b) { return b.y > h + 70 || b.x < -40 || b.x > w + 40; });
        if (hunt >= 0) {
            hunt += dt;
            hit = max(0.f, hit - dt);
            roar = max(0.f, roar - dt);
            if (homeTimer) {
                homeTimer += dt;
                yx += clamp(rope - yx, -dt * 480, dt * 480);
                if (abs(yx - rope) < 2)
                    yy -= dt * max(370.f, h * .87f);
                if (yy < -25) {
                    hunt = -1;
                    homeTimer = 0;
                }
            } else if (hunt < 1.17f) {
                yy = -20 + (targetY + 20) * smooth((hunt - .29f) / .88f);
            } else {
                int pick = -1;
                float best = 1e6f;
                for (int i = 0; i < int(stacks.size()); i++) {
                    auto& b = stacks[i];
                    if (b.n < 3)
                        continue;
                    float d = hypotf(b.x - yx, b.y - yy);
                    if (d < best) {
                        best = d;
                        pick = i;
                    }
                }
                if (pick >= 0) {
                    Stack b = stacks[pick];
                    dir = b.x < yx ? -1 : 1;
                    float dx = b.x - dir * 42 - yx, dy = b.y - yy;
                    if (abs(dx) > 2)
                        stride = sinf(hunt * 12);
                    else
                        stride = 0;
                    yx += clamp(dx, -dt * 121, dt * 121);
                    yy += clamp(dy, -dt * 380, dt * 380);
                    if (best < 68 && hunt > nextAttack && !hit) {
                        if (!roar) {
                            roar = 1.16f;
                            sound.play(Roar);
                        } else if (roar < .49f) {
                            stacks.erase(stacks.begin() + pick);
                            shatter(b);
                            nextAttack = hunt + 1.6f;
                        }
                    }
                } else {
                    stride = 0;
                    yx += sinf(hunt * 2) * dt * 11;
                }
            }
        }
        if (fight) {
            float k = fmodf(fightTime, 1.6f);
            fightTime += dt;
            if (k > fmodf(fightTime, 1.6f)) {
                burst(w * (int(fightTime / 1.6f) % 2 ? .68f : .32f), ground - 46, 23);
                sound.play(Puff);
            }
        }
        if (cfg.spontaneous && time > flyAt && santaTime < 0) {
            santa();
            flyAt = time + rnd(1200, 3300);
        }
        if (santaTime >= 0) {
            santaTime += dt;
            if (giftY == -1 && flyX() >= dropX) {
                giftY = flyY();
                giftV = 0;
            }
            if (santaTime > 9)
                santaTime = -1;
        }
        if (reward) {
            reward = max(0.f, reward - dt);
            if (!reward)
                giftY = -2;
        } else if (giftY >= 0) {
            if (giftKey && banks.contains(giftKey)) {
                auto& b = banks.at(giftKey);
                dropX = b.x + giftOffset;
                giftY = b.top(dropX);
                giftAge += dt;
                if (giftAge > 180) {
                    giftKey = 0;
                    giftY = -2;
                }
            } else {
                giftKey = 0;
                giftV += dt * 350;
                float v = giftY + giftV * dt;
                if (auto b = at(dropX, giftY - 1, v)) {
                    giftKey = b->key;
                    giftOffset = dropX - b->x;
                    giftY = b->top(dropX);
                    sound.play(Gift, .46f);
                } else
                    giftY = v;
            }
        }
        if (bury >= 0) {
            bury += dt;
            if (bury > 15) {
                bury = -1;
                clear();
            }
        }
        if (ploughTime >= 0 || drive) {
            if (drive) {
                float target = ground;
                if (auto roof = at(mouse.x, mouse.y - 25, h + 1))
                    target = roof->y;
                float diff = clamp(mouse.x, 0.f, w) - px;
                if (abs(diff) > 4)
                    ploughDir = diff > 0 ? 1 : -1;
                px += clamp(diff, -dt * 440, dt * 440);
                py += clamp(target - py, -dt * 385, dt * 385);
            } else {
                ploughTime += dt;
                if (park > 0) {
                    park -= dt;
                    if (park <= 0)
                        ploughTime = -1;
                } else {
                    px += ploughDir * dt * max(218.f, w / 7);
                    if (lane == 0 && px > w + 80) {
                        lane = 1;
                        ploughDir = -1;
                        py = h;
                    }
                    if (lane && px < 62) {
                        park = 2;
                        px = 62;
                    }
                }
            }
            for (auto& [id, b] : banks)
                if (fabsf(b.y - py) < 7 && b.visible(px + ploughDir * 41))
                    b.take(px + ploughDir * 41, 61, dt * 880);
        }
    }
    void draw(Canvas& c);
};
void CharacterSystem::draw(Canvas& c) {
    drawBanks(c);
    if (cfg.fire)
        fireplace(c, w * .68f, ground, time);
    for (auto& d : ink) {
        float a = unit(d.life * .5f);
        c.circle(d.pos.x, d.pos.y, 5, 0x6d91b0, a * .6f);
        c.circle(d.pos.x, d.pos.y - 1, 3.8f, 0xffffff, a * .82f);
    }
    auto show = [&](Stack b) {
        if (b.n == 3)
            Art::man(c, b.x, b.y, b.r * (1 + .07f * expf(-4 * b.age) * sinf(b.age * 17)), 0);
        else {
            Art::ball(c, b.x, b.y - b.r, b.r);
            if (b.n == 2)
                Art::ball(c, b.x, b.y - b.r * 2.35f, b.r * .82f);
        }
        if (inside(b.bounds(), mouse))
            c.glow(b.x, b.y - b.r, 34, 32, 0xffffb3, .25f);
    };
    for (auto b : stacks)
        if (!b.key || banks.at(b.key).visible(b.x))
            show(b);
    if (holding)
        show(held);
    if (fight) {
        float k = fmodf(fightTime, 1.6f) / 1.6f;
        bool left = int(fightTime / 1.6f) % 2 == 0;
        for (int i = 0; i < 2; i++)
            Art::man(c, w * (.32f + i * .36f), ground - 3, 15, sinf((k + i) * pi) * 7, i == 1,
                     5 + 7 * sinf(k * pi * 2));
        Art::ball(c, lerp(.32f, .68f, left ? k : 1 - k) * w, ground - 44 - 142 * 4 * k * (1 - k), 7);
    }
    if (hunt >= 0) {
        float bottom = targetY * smooth(hunt / .39f);
        c.line(rope, 0, rope, bottom, 0x8e5717, 4.1f);
        c.line(rope - 1, 0, rope - 1, bottom, 0xffcf57, 2.1f);
        for (float v = 0; v < bottom; v += 8)
            c.line(rope - 1, v, rope + 1, v + 2, 0xdf9525, 1.3f);
        c.circle(rope, bottom, 4, 0xe29c3e);
        Art::yeti(c, yx, yy, time, hit / .38f, unit(roar * 3), homeTimer ? sinf(time * 15) : stride, dir < 0);
        if (inside(yetiBox(), mouse) && !homeTimer && roar < .1f)
            Art::bubble(c, yx, yy - 125, format(L"{} more!", 3 - hits), 98);
    }
    if (santaTime >= 0)
        Art::santa(c, flyX(), flyY(), time);
    if (reward)
        Art::bubble(c, clamp(dropX, 125.f, max(125.f, w - 125)), giftY - 36, message, 248);
    else if (giftY > 0) {
        if (inside(giftBox(), mouse))
            c.glow(dropX, giftY - 20, 48, 48, 0xffdd63, .89f);
        Art::parcel(c, dropX, giftY);
        c.star(dropX + 14, giftY - 27, 6, 0xfff4a8, wave(time * 5));
    }
    if (drive || ploughTime >= 0)
        Art::plough(c, px, py, .9f, ploughDir, time, park <= 0);
    if (bury >= 0) {
        constexpr int rows = 5;
        float step = h / rows, prog = smooth(bury / 5.3f), travel = max(0.f, (bury - 6) * rows / 9.f);
        int row = int(travel);
        float part = travel - row;
        int direction = row % 2 ? -1 : 1;
        float center = lerp(-140.f, w + 140, direction == 1 ? part : 1 - part);
        for (int i = rows - 1; i >= row; i--) {
            float bottom = h - i * step, top = max(bottom - step, h - (h + 25) * prog);
            if (top >= bottom)
                continue;
            float a = 0, b = w;
            if (i == row && bury >= 6) {
                if (direction == 1)
                    a = max(0.f, center);
                else
                    b = min(w, center);
            }
            if (b <= a)
                continue;
            c.clip({a, 0, b, h});
            c.wash({a, top - 1, b, bottom + 1}, 0xf9fcff, 0xdfeafa);
            if (i == row && bury >= 6) {
                vector<P> pts{{a, bottom - 18}, {b, bottom - 18}};
                for (float x = b; x >= a - 6; x -= 6)
                    pts.push_back({x, bottom + 3 * sinf(x * .034f) + 1.2f * cosf(x * .155f)});
                c.path(pts.data(), pts.size(), c.grad(box(a, bottom - 18, b - a, 19), 0xdfeafa, 0x839bc3));
            }
            if (top > bottom - step || i == rows - 1)
                for (float x = a; x < b + 25; x += 18)
                    c.dot(x, top, 23, 4 + 4 * wave(x * .09f), 0xf9fcff);
            c.pop();
        }
        if (bury >= 6)
            Art::plough(c, center, h - row * step - 2, clamp(step / 92, 1.2f, 2.65f), direction, time, true);
    }
    drawWeather(c);
    ice.render(c, w, h);
}
