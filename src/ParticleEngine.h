#pragma once
#include "WindowTracker.h"
#include "Graphics.h"
#include "Audio.h"

struct Bank : Roof {
    static constexpr float step = 4;
    vector<float> depth;
    float speed = 0, cooldown = 0;
    vector<float> ice;
    int index(float px) const { return clamp(int((px - x) / step), 0, int(depth.size()) - 1); }
    float top(float px) const { return y - depth[index(px)]; }
    float cap(float idle) const {
        float limit = kind == Kind::Icon      ? 14.f
                      : kind == Kind::Window  ? 28.f
                      : kind == Kind::Taskbar ? 35.f
                                              : 46.f;
        return min(y + 3, limit * cfg.amount * .01f * (1 + idle * 7));
    }
    void land(float px, float mass, float idle) {
        int i = index(px);
        float limit = cap(idle);
        if (limit <= 0)
            return;
        for (int j = max(i - 3, 0); j <= min(i + 3, int(depth.size() - 1)); j++) {
            float a = 1 - .26f * abs(i - j);
            depth[j] = min(limit, depth[j] + mass * a * a);
        }
    }
    float take(float px, float radius, float amount) {
        float mass = 0;
        for (int i = index(px - radius); i <= index(px + radius); i++) {
            float d = min(depth[i], amount * unit(1 - abs(x + i * step - px) / (radius + step)));
            depth[i] -= d;
            mass += d * step;
        }
        return mass;
    }
};
struct Particle {
    float x, y, vx, vy, size, seed;
};
struct Debris {
    float x, y, vx, vy, r, life;
    int color, bounce;
    Key ignore;
};
struct Decoration {
    Key key;
    float offset, life, angle;
    int color;
};
struct ParticleEngine {
    float w, h, ground, time = 0, idle = 0, lastSync = -1, nextPuff = 0, lightning = 0, stormAt = 6;
    bool reduced = false, eco = false;
    int sky = -1;
    map<Key, Bank> banks;
    vector<vector<Bank*>> bins;
    vector<Particle> flakes;
    vector<Debris> debris;
    vector<Decoration> scatter;
    vector<Debris> delayed;
    explicit ParticleEngine(Monitor m) : w(m.w), h(m.h), ground(m.floor()), bins(int(w / 64) + 1) {}
    void burst(float x, float y, int n, int c = 0xf5fbff, float speed = 90) {
        for (int j = 0; j < n && debris.size() < 2400; j++)
            debris.push_back(
                {x, y, rnd(-speed, speed), rnd(-speed * 1.6f, 0), rnd(.9f, 3.8f), rnd(.28f, .8f), c, -1, 0});
    }
    void shed(Bank& b, float velocity) {
        for (int j = 0; j < int(b.depth.size()); j += 3) {
            float d = 0;
            for (int k = j; k < min(j + 3, int(b.depth.size())); k++) {
                d += b.depth[k];
                b.depth[k] *= .08f;
            }
            float x = b.x + j * Bank::step;
            if (d < 1 || !b.visible(x) || debris.size() >= 2200)
                continue;
            debris.push_back({x, b.y - d / 6, clamp(-velocity * .16f, -280.f, 280.f) + rnd(-50, 50),
                              rnd(-145, -20), clamp(sqrtf(d * 1.22f), 2.f, 14.f), 4, 0xeaf5ff, 0, b.key});
        }
        b.cooldown = .38f;
    }
    void sync(const vector<Roof>& roofs) {
        float dt = max(.016f, time - lastSync);
        lastSync = time;
        set<Key> keys;
        for (auto& bin : bins)
            bin.clear();
        for (auto& roof : roofs) {
            keys.insert(roof.key);
            auto& b = banks[roof.key];
            bool fresh = b.depth.empty();
            if (!fresh && roof.kind == Kind::Window) {
                float v = (roof.x - b.x) / dt;
                float speed = hypotf(v, (roof.y - b.y) / dt);
                if (!b.cooldown && ((speed > 1180 && speed * dt > 15) || (v * b.speed < -140000)))
                    shed(b, v);
                b.speed = v;
            }
            static_cast<Roof&>(b) = roof;
            b.depth.resize(max(2, int(ceilf(b.w / Bank::step)) + 1), 0);
            b.ice.resize(int(b.w / 71), 0);
            if (fresh && cfg.active && cfg.sky <= Heavy && cfg.amount) {
                for (int i = 0; i < int(b.depth.size()); i++)
                    b.depth[i] = min(b.cap(idle),
                                     (2.6f + wave(i * .31f) * 1.6f + wave(i * .083f) * 2 + rnd(-.3f, .3f)) *
                                         (b.kind == Kind::Floor ? 1.35f : 1.f));
            }
            if (!b.spans.empty())
                for (int i = max(0, int(b.x / 64)); i <= min(int(bins.size() - 1), int((b.x + b.w) / 64));
                     i++)
                    bins[i].push_back(&b);
        }
        erase_if(banks, [&](auto& pair) { return !keys.contains(pair.first); });
    }
    Bank* at(float x, float y, float end, Key ignore = 0) {
        if (x < 0 || x >= w)
            return nullptr;
        Bank* hit = nullptr;
        for (auto b : bins[int(x / 64)]) {
            if (b->key == ignore || b->y < y - 1 || !b->visible(x))
                continue;
            float top = b->top(x);
            if (top <= end && top >= y - 1) {
                hit = b;
                end = top;
            }
        }
        return hit;
    }
    Bank* drift(P p, float range = 5) {
        if (p.x < 0 || p.x >= w)
            return nullptr;
        for (auto b : bins[int(p.x / 64)])
            if (b->visible(p.x) && p.y >= b->top(p.x) - range && p.y <= b->y + range &&
                b->top(p.x) < b->y - .6f)
                return b;
        return nullptr;
    }
    void clear() {
        for (auto& [key, b] : banks) {
            fill(b.depth.begin(), b.depth.end(), 0.f);
            fill(b.ice.begin(), b.ice.end(), 0.f);
        }
        scatter.clear();
        debris.clear();
    }
    void respawn(Particle& p, bool anywhere) {
        float z = rnd();
        p = {rnd(0, w), anywhere ? rnd(0, h) : -rnd(2, 30), rnd(-9, 9), 32 + z * z * 84, .54f + z * z * 1.9f,
             rnd(0, 20)};
        if (sky == Rain || sky == Storm) {
            p.vy = 430 + z * 370;
            p.vx = sky == Rain ? -46.f : -235.f;
        }
        if (sky == Leaves || sky == Petals) {
            p.vy = 35 + z * 50;
            p.size = (sky == Leaves ? 9.f : 5.f) * (.45f + z);
        }
        if (sky == Fireflies || sky == Clear) {
            p.y = anywhere ? rnd(0, h) : h;
            p.vy = -rnd(5, 28);
        }
        if (sky == Meteors) {
            p.x = rnd(0, w * 1.7f);
            p.y = -rnd(0, 4 * h);
            p.vx = -660;
            p.vy = 370;
        }
        if (sky == Mist || sky == Cloud) {
            p.x = anywhere ? rnd(-300, w) : -320;
            p.y = rnd(0, h * (sky == Cloud ? .4f : 1.f));
            p.vy = 0;
            p.vx = rnd(6, 23);
        }
    }
    void tick(float dt, float secondsIdle, P mouse, P delta, bool shift) {
        time += dt;
        idle = unit((secondsIdle - 30) / 380);
        if (sky != cfg.sky) {
            sky = cfg.sky;
            flakes.clear();
            scatter.clear();
        }
        if (time >= stormAt) {
            stormAt = time + rnd(5, 14);
            if (sky == Storm && !reduced)
                lightning = .19f;
        }
        lightning = max(0.f, lightning - dt);
        static const float counts[] = {510, 1410, 590, 760, 82, 125, 94, 5, 21, 14, 55};
        int count = cfg.active ? int(clamp(counts[sky] * cfg.density * .01f * (w * h / 1900000) *
                                               (eco ? .45f : 1.f) * (reduced ? .36f : 1.f),
                                           1.f, 4200.f))
                               : 0;
        if (flakes.size() > size_t(count))
            flakes.resize(count);
        while (int(flakes.size()) < count)
            respawn(flakes.emplace_back(), true);
        bool blow = cfg.blower && shift && hypotf(delta.x, delta.y) > .9f;
        float heading = atan2f(delta.y, delta.x);
        auto cone = [&](float x, float y) {
            float dx = x - mouse.x, dy = y - mouse.y, r = hypotf(dx, dy);
            return r < 180 && (r < 28 || (dx * cosf(heading) + dy * sinf(heading)) > .67f * r);
        };
        for (auto& [id, b] : banks) {
            if (b.spans.empty())
                continue;
            b.cooldown = max(0.f, b.cooldown - dt);
            float cap = b.cap(idle);
            bool warm = cfg.fire && abs(b.y - ground) < 240;
            for (int i = 0; i < int(b.depth.size()); i++) {
                float &d = b.depth[i], x = b.x + i * Bank::step;
                if (x < 0 || x > w)
                    continue;
                if ((cfg.active && sky > Heavy) || d > cap)
                    d = max(0.f, d - 4 * dt);
                if (d > 0 && warm)
                    d = max(0.f, d - dt * 19 * unit(1 - hypotf(x - w * .68f, b.y - ground) / 240));
                if (d > 0 && blow && cone(x, b.y - d)) {
                    if (rnd() < .18f)
                        burst(x, b.y - d, 2, 0xffffff, 160);
                    d = max(0.f, d - 100 * dt);
                }
                if (i > 0 && i + 1 < int(b.depth.size())) {
                    float avg = (b.depth[i + 1] + b.depth[i - 1]) * .5f;
                    d = max(0.f, d + (avg - d) * min(1.f, dt * (abs(d - avg) > 1.3f ? 13.f : .63f)));
                }
                if (cfg.active && sky <= Heavy && idle > 0 && b.visible(x))
                    d = min(cap, d + dt * idle * (1.9f + wave(i * .161f)));
            }
            if (cfg.icicles && b.kind == Kind::Window)
                for (int j = 0; j < int(b.ice.size()); j++)
                    b.ice[j] = min(12 + 28 * wave(j * 7.31f), b.ice[j] + dt * (secondsIdle > 5 ? 3 : 1.2f));
        }
        float wind = sin(time * .34f) * 15 + sin(time * .74f) * 8;
        for (auto& p : flakes) {
            float step = dt * (reduced ? .42f : 1.f), prev = p.y;
            p.x += step * (p.vx + (sky <= Heavy || sky == Petals || sky == Leaves || sky == Fireflies
                                       ? wind + 18 * sinf(time * 1.6f + p.seed)
                                       : 0));
            p.y += step * (p.vy + (sky == Fireflies ? 18 * cosf(time + p.seed) : 0));
            if (blow && cone(p.x, p.y)) {
                p.x += 280 * cosf(heading) * dt;
                p.y += 280 * sinf(heading) * dt;
            }
            if (sky != Meteors && sky != Cloud && sky != Mist) {
                if (p.x < 0)
                    p.x += w;
                if (p.x >= w)
                    p.x -= w;
            }
            if (sky <= Petals && p.y >= 0) {
                if (auto b = at(p.x, prev, p.y)) {
                    if (sky <= Heavy) {
                        b->land(p.x, .36f + p.size * .42f, idle);
                        if (b->kind == Kind::Taskbar)
                            banks.at(Ground).land(p.x, .52f, idle);
                        if (p.size > 1.8f && time > nextPuff) {
                            sound.play(Puff, .075f);
                            nextPuff = time + rnd(2, 6);
                        }
                    } else if (sky <= Storm) {
                        if (rnd() < .18f)
                            burst(p.x, b->y, 2, 0xc0e7ff, 35);
                    } else if (scatter.size() < 480)
                        scatter.push_back(
                            {b->key, p.x - b->x, rnd(4, 16), p.seed, sky == Petals ? 0xffbfda : 0xe28330});
                    respawn(p, false);
                    continue;
                }
            }
            if (p.y > h + 3 || (p.vy < 0 && p.y < -3) || p.x < -340 ||
                ((sky == Mist || sky == Cloud) && p.x > w + 340))
                respawn(p, false);
        }
        erase_if(scatter, [&](Decoration& a) { return (a.life -= dt) <= 0 || !banks.contains(a.key); });
        delayed.clear();
        for (auto& d : debris) {
            d.life -= dt;
            float prev = d.y;
            d.x += dt * d.vx;
            d.vy += dt * 590;
            d.y += dt * d.vy;
            if (d.bounce >= 0 && d.vy > 0) {
                if (auto b = at(d.x, prev, d.y + 1, d.ignore)) {
                    d.y = b->top(d.x) - 1;
                    if (!d.bounce && d.vy > 95) {
                        d.vy *= -.29f;
                        d.vx *= .6f;
                        d.bounce++;
                        for (int i = 0; i < 4; i++)
                            delayed.push_back(
                                {d.x, d.y, rnd(-70, 70), rnd(-108, -20), rnd(1, 3), .4f, 0xffffff, -1, 0});
                    } else {
                        b->land(d.x, d.r * d.r * .09f, idle);
                        d.life = 0;
                    }
                }
            }
        }
        erase_if(debris, [&](const Debris& d) { return d.life <= 0 || d.y > h + 20; });
        debris.insert(debris.end(), delayed.begin(), delayed.end());
    }
    void drawBanks(Canvas& c);
    void drawWeather(Canvas& c);
};
