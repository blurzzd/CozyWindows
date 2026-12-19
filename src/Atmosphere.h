#pragma once
#include "ParticleEngine.h"
inline void twig(Canvas& c, float x, float y, float a, float r, int col, float alpha) {
    float dx = r * cosf(a), dy = r * sinf(a);
    c.poly(
        {{x - dx, y - dy}, {x - dy * .42f, y + dx * .42f}, {x + dx, y + dy}, {x + dy * .46f, y - dx * .46f}},
        col, alpha);
    c.line(x - dx, y - dy, x + dx * .8f, y + dy * .8f, 0xffefb5, .8f, alpha * .5f);
}
void ParticleEngine::drawBanks(Canvas& c) {
    vector<P> pts;
    for (auto& [key, b] : banks) {
        for (auto [lo, hi] : b.spans) {
            float x0 = lo + b.x, x1 = hi + b.x, y = b.y;
            if (x1 <= x0)
                continue;
            int start = b.index(x0), end = b.index(x1);
            if (*max_element(b.depth.begin() + start, b.depth.begin() + end + 1) > .25f) {
                pts.clear();
                pts.push_back({x0, b.top(x0)});
                for (int i = start + 1; i <= end; i++) {
                    float d = b.depth[i];
                    pts.push_back({b.x + i * b.step, y - d});
                }
                pts.push_back({x1, b.top(x1)});
                pts.push_back({x1, y + .5f});
                pts.push_back({x0, y + .5f});
                c.path(pts.data(), pts.size(),
                       c.grad(box(x0, y - 11, x1 - x0, 12), 0xffffff, 0xc0d5e7, .98f));
                for (size_t i = 0; i < pts.size() - 2; i++)
                    pts[i].y = min(y, pts[i].y + 1.15f);
                c.path(pts.data(), pts.size(), c.grad(box(x0, y - 9, x1 - x0, 10), 0xfafdff, 0xdbeafa, .84f));
                c.wash(box(x0, y, x1 - x0, 1.9f), 0x526783, 0x697f95, .2f);
            }
            if (b.kind != Kind::Window)
                continue;
            c.clip({x0, 0, x1, h});
            if (cfg.icicles)
                for (int j = 0; j < int(b.ice.size()); j++) {
                    float x = b.x + j * 71 + 32, d = b.ice[j];
                    if (d < 1 || x < x0 || x > x1)
                        continue;
                    for (int v = 0; v < 3; v++) {
                        float len = d * (1 - v * .27f), r = 4 - v * .6f, u = x + v * 9;
                        c.poly({{u - r, y}, {u + r, y}, {u + .3f, y + len}}, 0x9fe0ff, .83f);
                        c.line(u - r + 1, y, u, y + len, 0xffffff, 1.2f, .9f);
                        c.circle(u, y + len, 1, 0xeaffff);
                    }
                }
            if (cfg.lights) {
                int colors[] = {0xff504f, 0xffc239, 0x4ceed2, 0xff85c4, 0x9eb7ff};
                auto sag = [](float x) { return 6 - 5 * cosf(x * .0462f); };
                for (int j = int(lo / 6); j * 6 < hi; j++) {
                    float u = j * 6.f;
                    c.line(b.x + u, y + sag(u), b.x + u + 6, y + sag(u + 6), 0x253124, 1.5f);
                }
                for (int j = int(lo / 22); j * 22 < hi; j++) {
                    float x = b.x + j * 22 + 9, yy = y + sag(j * 22.f + 9) + 4;
                    float a = cfg.beat  ? .25f + .75f * sound.pulse
                              : reduced ? .8f
                                        : .48f + .51f * wave(time * 2.7f + j * 6.912f);
                    int col = colors[j % 5];
                    c.glow(x, yy, 17, 17, col, a * .95f);
                    c.dot(x, yy, 3.2f, 4.6f, col, a);
                    c.dot(x - .5f, yy - .3f, 1.35f, 2.4f, 0xfff9dc, a);
                    c.rect(box(x - 2, yy - 6, 4, 3), 0x3c4534);
                }
            }
            c.pop();
        }
    }
    for (auto& f : scatter) {
        auto& b = banks.at(f.key);
        float x = b.x + f.offset;
        if (b.visible(x))
            twig(c, x, b.y - 2, f.angle * .04f, 6, f.color, unit(f.life));
    }
}
void ParticleEngine::drawWeather(Canvas& c) {
    if (cfg.active && sky >= 0) {
        constexpr int tint[] = {0,        0xaac6ff, 0x36658e, 0x182b48, 0xff8e2c, 0xffc9dd,
                                0x0b1638, 0x080d32, 0xc6d4da, 0xc9d2da, 0xffc062};
        constexpr float opacity[] = {0, .027f, .08f, .18f, .05f, .04f, .14f, .22f, .13f, .06f, .034f};
        if (opacity[sky])
            c.rect({0, 0, w, h}, tint[sky], opacity[sky]);
        if (lightning > 0 && sky == Storm)
            c.rect({0, 0, w, h}, 0xe4eeff, .32f * wave(74 * lightning));
    }
    for (auto& p : flakes) {
        float x = p.x, y = p.y, r = p.size;
        if (sky != Cloud && sky != Mist && (y < -12 || x < -8 || x > w + 70))
            continue;
        float a = .64f + .31f * sinf(time * 1.9f + p.seed);
        switch (sky) {
        case Heavy:
        case Snow: {
            float alpha = min(.99f, .26f + r * .29f + a * .13f);
            float lean = cosf(p.seed + time * 1.9f);
            if (r > 1.92f)
                c.glow(x, y, r * 2.15f, r * 2.15f, 0xe0f3ff, .29f);
            c.dot(x, y, r * (.79f + .18f * lean), r, 0xffffff, alpha);
            if (r > 2.25f)
                c.line(x - r * lean, y - r * .6f, x + r * lean, y + r * .6f, 0xffffff, .93f, alpha);
            break;
        }
        case Rain:
        case Storm:
            c.line(x, y, x - p.vx * .028f, y - p.vy * .028f, 0xc9e6ff, r * .56f, .22f + .34f * a);
            break;
        case Leaves:
        case Petals:
            if (sky == Petals) {
                c.dot(x, y, r, r * (.4f + a * .44f), 0xffbdd3, .92f);
                c.dot(x - r * .55f, y - r * .25f, r * .5f, r * .42f, 0xffe6ef);
            } else
                twig(c, x, y, p.seed + time * 1.65f, r,
                     p.seed < 6    ? 0xa73c18
                     : p.seed < 14 ? 0xe58126
                                   : 0xf2bc3c,
                     .92f);
            break;
        case Fireflies:
            c.glow(x, y, 18, 18, 0xedff6d, a * a);
            c.circle(x, y, r, 0xfffdac, a);
            break;
        case Meteors:
            for (int j = 0; j < 20; j++)
                c.line(x + j * 5, y - j * 2.8f, x + (j + 1) * 5, y - (j + 1) * 2.8f, 0xdbefff, 2,
                       (20 - j) * .046f);
            c.glow(x, y, 12, 12, 0xbecfff, .85f);
            c.star(x, y, 5, 0xffffff);
            break;
        case Cloud:
        case Mist:
            c.glow(x, y, 325, sky == Mist ? 63.f : 110.f, 0xf2f9ff, sky == Mist ? .17f : .32f);
            if (sky == Cloud)
                c.glow(x - 60, y - 38, 110, 110, 0xffffff, .21f);
            break;
        case Clear:
            c.glow(x, y, 5, 5, 0xffe9ab, .5f * a);
            break;
        }
    }
    if (sky == Clear && cfg.active)
        c.glow(w * .78f, 0, w * .5f, h * .8f, 0xffe68a, .19f);
    for (auto& d : debris) {
        float a = unit(d.life * 3);
        if (d.r >= 4) {
            c.dot(d.x, d.y, d.r, d.r * .82f, 0xb1c3e3, a);
            c.dot(d.x - 1, d.y - 2, d.r, d.r * .78f, d.color, a);
        } else
            c.line(d.x, d.y, d.x + d.vx * .012f + .1f, d.y + d.vy * .012f + .1f, d.color, d.r, a);
    }
}
void fireplace(Canvas& c, float x, float y, float t) {
    c.glow(x, y - 35, 260, 204, 0xff7016, .21f + .09f * wave(9 * t));
    for (int j = 0; j < 3; j++) {
        float u = x - 73 + 10 * j, v = y - j * 10 - 5;
        auto m = c.matrix();
        c.transform(Mat::Rotation(6.f - j * 6, {x, v}) * m);
        c.wash(box(u, v - 12, 146 - j * 10.f, 23), 0xad6541, 0x401c10, 1, 8);
        for (int i = 0; i < 4; i++)
            c.line(u + i * 17, v - 7 + i * 4, u + 38 + i * 17, v - 7 + i * 4, 0x472210, 1.6f);
        c.dot(x + 70, v, 8, 11, 0xd99959);
        for (int i = 0; i < 3; i++)
            c.ring(x + 70, v, float(i * 2 + 2), 0x7d4921, .75f);
        c.transform(m);
    }
    for (int j = 0; j < 45; j++) {
        float k = fmodf(t * (.67f + .013f * (j % 23)) + .618f * j, 1.f);
        float px = x + sinf(j * 9.3f) * (47 - 18 * k) + 14 * k * cosf(t * 9 + j * 4.14f + 5 * k);
        float py = y - 27 - k * (75 + 56 * wave(j * 3.4f));
        float r = 2 + 10 * (1 - k);
        c.glow(px, py, r * 1.8f, r * 2.7f,
               k < .28f   ? 0xffdc42
               : k < .57f ? 0xff800c
                          : 0xed2805,
               .76f - k * .65f);
        if (j % 3 == 0)
            c.circle(px + 22 * sinf(j * 15 + k * 4), py - k * 97, 1.5f, 0xffcc54, 1 - k);
    }
    // Layer hot cores in the log bed and curl each tip in its own updraft.
    for (int j = -4; j <= 4; j++) {
        float u = x + j * 10.4f, base = y - 19 + 5 * sinf(j * 4.f);
        float height =
            (56.f - 6 * abs(j)) * (1 + .4f * sinf(t * 8 + j * 4.25f) + .29f * cosf(t * 13 + j * 3.f));
        for (int i = 0; i < 14; i++) {
            float k = i / 14.f, r = 10 * (1 - k) + 1;
            float a = u + 9 * k * sinf(t * 7 + j * 3 - k * 3), b = base - k * height;
            c.glow(a, b, 1.8f * r, r * 2.6f, k > .58f ? 0xff5d00 : 0xffbe15, .9f - k * .3f);
            c.dot(a, b, r * .63f, r * 1.1f, k > .54f ? 0xffde37 : 0xfff89e, .97f - k * .77f);
        }
    }
}
