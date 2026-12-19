#pragma once
#include "Atmosphere.h"
namespace Art {
void ball(Canvas& c, float x, float y, float r) {
    c.circle(x, y, r, 0xb7c9e0);
    c.dot(x, y - r * .09f, r * .976f, r * .9f, 0xeaf0f9);
    c.glow(x - r * .24f, y - r * .29f, r * 1.1f, r, 0xffffff, 1);
    c.circle(x - r * .41f, y - r * .42f, r * .21f, 0xffffff, .55f);
}
void man(Canvas& c, float x, float y, float r, float angle, bool green = false, float arm = 0) {
    auto m = c.matrix();
    c.transform(Mat::Scale(r / 15, r / 15) * Mat::Rotation(angle) * Mat::Translation(x, y) * m);
    int scarf = green ? 0x16734f : 0xcb1734;
    c.dot(1, -1, 18, 3, 0x437494, .19f);
    c.line(-7, -34, -23, -43 + arm, 0x683f2c, 1.9f);
    c.line(-19, -40 + arm, -19, -47 + arm, 0x683f2c, 1.5f);
    c.line(5, -34, 22, -40 - arm, 0x683f2c, 1.9f);
    c.line(18, -39 - arm, 20, -45 - arm, 0x683f2c, 1.5f);
    if (!arm) {
        c.line(22, -6, 25, -49, 0x926036, 2);
        for (int i = 0; i < 8; i++)
            c.line(22, -11, 18 + i * 1.2f, 0, i % 2 ? 0xa86a2a : 0xf5c344, 1.35f);
    }
    ball(c, 0, -15, 15);
    ball(c, 0, -34, 11.9f);
    ball(c, 0, -50, 9.7f);
    for (int i = 0; i < 3; i++)
        c.circle(1, -37 + i * 6.f, 1.55f, 0x302a31);
    c.circle(-3, -51, 1.27f, 0x271f29);
    c.circle(4, -51, 1.25f, 0x271f29);
    c.poly({{1, -50}, {12, -47}, {1, -47}}, 0xea7a15);
    for (int i = -2; i <= 2; i++)
        c.circle(1 + i * 1.8f, -44.5f - i * i * .49f, .69f, 0x482619);
    c.rect({-10, -44, 10, -39.4f}, scarf, 1, 2.1f);
    c.rect({6, -43, 10, -30}, scarf, 1, 1);
    c.line(6, -35, 10, -35, 0xf6bf65, 1.6f);
    if (green) {
        c.circle(0, -55, 9, 0x11684f);
        c.rect({-10, -58, 10, -54}, 0x33a284, 1, 2);
        c.circle(0, -64, 3.8f, 0xffdb72);
    } else {
        c.rect({-8, -69, 8, -55}, 0x202235, 1, 2);
        c.rect({-8, -60, 8, -56}, scarf);
        c.rect({-12, -56, 12, -53}, 0x191c29, 1, 1.5f);
        c.line(-7, -69, 6, -69, 0xeffbff, 2);
    }
    c.transform(m);
}
void bubble(Canvas& c, float x, float y, wstring_view s, float w) {
    c.rect(box(x - w / 2, y - 36, w, 32), 0x241815, .24f, 13);
    c.poly({{x - 7, y - 14}, {x - 17, y + 5}, {x + 10, y - 14}}, 0xfffaf0);
    c.rect(box(x - w / 2, y - 38, w, 31), 0xfffaf0, 1, 12);
    c.text(s, box(x - w / 2, y - 38, w, 30), 14, 0x282133, 800, 0, 1);
}
void yeti(Canvas& c, float x, float y, float t, float hit, float roar, float stride, bool flip) {
    auto m = c.matrix();
    c.transform(Mat::Scale(flip ? -1.f : 1.f, 1.f) * Mat::Rotation(-16 * hit + 2 * stride) *
                Mat::Translation(x, y - abs(stride) * 3) * m);
    auto fluff = [&](float a, float b, float w, float h, int col) {
        c.dot(a, b, w, h, col);
        for (int j = 0; j < 20; j++) {
            float an = j * pi * .1f, r = 2.3f + 2.6f * wave(10.27f * j);
            c.circle(a + w * cosf(an), b + h * sinf(an), r, j < 10 ? 0xd4e1f1 : col);
        }
    };
    for (int side : {-1, 1}) {
        float u = side * 17.f, v = -8 + side * stride * 4;
        fluff(u, v, 13, 6, 0xc0d3e2);
        auto local = c.matrix();
        float raise = side > 0 ? roar : 0;
        c.transform(Mat::Rotation(-side * (13 + 121 * raise) + 9 * sinf(9 * t), {side * 24.f, -65}) * local);
        fluff(26.f * side, -49, 9.3f, 21, 0xf1f6fe);
        c.dot(side * 26.f, -27, 9, 10, 0x7890a2);
        c.transform(local);
    }
    c.dot(0, -55, 26, 27, 0xd7162e);
    c.poly({{-23, -58}, {23, -58}, {43, -13}, {-43, -13}}, 0xe4142d);
    c.rect({-27, -50, 27, -44}, 0x149845, 1, 2);
    c.line(-3, -47, -10, -34, 0x31a744, 3);
    c.line(-2, -47, 4, -35, 0x187839, 4);
    for (int j = -3; j <= 3; j++)
        c.star(j * 10.f, -23 + 5 * sinf(j * 3.1f + 2), 3.7f, 0xffcf27, 1, 5);
    for (int j = -7; j <= 7; j++)
        c.circle(j * 5.9f, -13 + sinf(j * .71f + t * 4), 5, 0xf9fcff);
    fluff(1, -83, 29, 25, 0xf6fbff);
    c.dot(6, -83, 22, 18, 0x899fb4);
    for (float a : {-2.f, 14.f}) {
        c.circle(a, -89, 7.5f, 0x465269);
        c.circle(a, -90, 6.1f, 0xf8fbff);
        c.circle(a + 2, -88, 2, 0x253049);
    }
    c.line(-10, -98, 4, -94, 0x364052, 2.6f);
    c.line(10, -94, 22, -98, 0x364052, 2.6f);
    c.dot(9, -81, 7, 3.7f, 0x293142);
    c.dot(8, -72 + roar * 4, 11, 3.3f + roar * 10, 0x41162a);
    if (roar > .15f)
        c.dot(8, -67 + roar * 6, 7, roar * 4, 0xde4852);
    for (float a : {0.f, 6.f, 12.f})
        c.poly({{a, -75 - 5 * roar}, {a + 5, -75 - 5 * roar}, {a + 3, -69 + roar}}, 0xfff9db);
    for (float a : {1.f, 11.f})
        c.poly({{a, -70 + 13 * roar}, {a + 4, -70 + 13 * roar}, {a + 2, -74 + 10 * roar}}, 0xfff9db);
    c.poly({{-5, -107}, {-18, -116}, {-19, -102}}, 0xdf0b28);
    c.poly({{-5, -107}, {5, -116}, {8, -102}}, 0xe11935);
    c.circle(-5, -107, 4.2f, 0xff5264);
    c.transform(m);
    if (roar > .2f)
        bubble(c, x + 10, y - 122, L"RAAWR!", 85);
}
void plough(Canvas& c, float x, float y, float s, int dir, float t, bool moving) {
    auto m = c.matrix();
    c.transform(Mat::Scale(s * dir, s) * Mat::Translation(x, y) * m);
    c.dot(0, 0, 67, 4, 0x324059, .32f);
    float b = sin(t * (moving ? 27 : 4)) * (moving ? .72f : .3f);
    c.image(Assets::Cat, box(-70, -70 + b, 140, 70), 1, false);
    c.glow(-8, -65, 15, 15, 0xffbf21, .2f + .65f * wave(t * 10));
    for (int j = 0; j < 5; j++) {
        float k = fmodf(t * .74f + j * .2f, 1.f);
        c.glow(-39 - 17 * k, -56 - 26 * k, 6 + k * 9, 6 + k * 9, 0xe7edff, .36f * (1 - k));
    }
    if (moving) {
        for (int i = 0; i < 20; i++) {
            float k = fmodf(t * 1.4f + .41f * i, 1.f);
            c.circle(66 + k * 25, -4 - k * (19 - 19 * k) + 4 * sinf(i * 8.f), 8 * (1 - k) + 1, 0xf5fbff,
                     .91f);
        }
    }
    c.transform(m);
}
void parcel(Canvas& c, float x, float y) {
    c.wash(box(x - 15, y - 25, 30, 25), 0xe62e42, 0x9d112e, 1, 2);
    c.rect(box(x - 17, y - 28, 34, 6), 0xf34f44, 1, 2);
    c.rect(box(x - 3, y - 28, 6, 28), 0xffd776);
    c.ring(x - 5, y - 32, 5, 0xffc948, 2.5f);
    c.ring(x + 5, y - 32, 5, 0xffc948, 2.5f);
}
void santa(Canvas& c, float x, float y, float t) {
    auto m = c.matrix();
    c.transform(Mat::Translation(x, y) * m);
    for (int j = 0; j < 42; j++) {
        float k = fmodf(t * 1.2f + j * .372f, 1.f);
        c.star(-54 - 154 * k, 11 + 18 * sinf(j * 14.23f + k * 4), 1.f + j % 4, 0xffda73, (1 - k) * .9f);
    }
    c.line(16, -1, 241, -7, 0xf7b641, 1.2f);
    for (int i = 0; i < 4; i++) {
        float u = 76 + i * 48.f, v = -5 + 6 * sinf(t * 5 - i);
        for (float d : {-1.f, 1.f}) {
            float q = 8 * sinf(t * 11 + i + d);
            c.line(u + d * 13, v, u + d * 15 + q, v + 9, 0x703e27, 3);
            c.line(u + d * 15 + q, v + 9, u + d * 14 + q * .5f, v + 16, 0x582e21, 2.5f);
        }
        c.dot(u, v, 18, 7.7f, 0x865237);
        c.dot(u + 3, v + 4, 10, 3.5f, 0xd3a26b);
        c.line(u + 11, v, u + 18, v - 15, 0x845031, 8);
        c.dot(u + 21, v - 16, 9, 5, 0x955734);
        c.circle(u + 22, v - 18, 1.3f, 0x2d1f24);
        for (int k = 0; k < 2; k++) {
            c.line(u + 17, v - 17, u + 12 - k * 5, v - 32, 0xc7985a, 2.4f);
            c.line(u + 14, v - 24, u + 17 - k * 6, v - 30, 0xe8c180, 1.7f);
        }
        if (i == 3) {
            c.circle(u + 30, v - 16, 3, 0xff4333);
            c.glow(u + 30, v - 16, 12, 12, 0xff2821, .93f);
        }
    }
    c.line(-53, 24, 43, 24, 0xffce65, 3);
    c.ring(43, 19, 5, 0xffce65, 2.8f);
    for (float z : {-32.f, 27.f})
        c.line(z, 24, z, 7, 0xffce65, 3);
    c.circle(-31, -7, 20, 0x8c4e27);
    c.dot(0, -13, 15, 19, 0xc90926);
    c.line(0, -16, 23, -6, 0xe20f26, 9);
    c.circle(24, -6, 4, 0x242331);
    c.circle(0, -31, 10, 0xffc48f);
    c.dot(3, -23, 10, 9, 0xfffafa);
    c.circle(5, -33, 1.1f, 0x211c23);
    c.circle(11, -30, 2.8f, 0xf18f62);
    c.poly({{-10, -36}, {-19, -45}, {7, -42}, {10, -36}}, 0xc51229);
    c.circle(-19, -45, 4, 0xffffff);
    c.rect({-11, -39, 12, -35}, 0xfff8ec, 1, 2);
    c.wash({-50, -4, 43, 15}, 0xdf1829, 0x8b0024, 1, 7);
    c.dot(-50, -8, 8, 19, 0xb20b28);
    c.line(-50, -5, 40, -5, 0xf5b540, 2);
    c.line(-48, 15, 40, 15, 0xffdd65, 2);
    c.star(-8, 5, 6, 0xffd568, 1, 5);
    c.glow(40, -5, 14, 14, 0xffdf82, .9f);
    c.transform(m);
}
} // namespace Art
