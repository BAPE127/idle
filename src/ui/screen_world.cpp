// World map: an animated overview of the ten kingdoms and the five Outer Reaches realms.
// The static land/sea is painted once into a texture; everything that moves is drawn live on top.
#include "ui.h"
namespace {
const int NK = 10, NN = 15;
const float NX[NN] = {610, 215, 1060, 955, 330, 330, 975, 640, 780, 505, 95, 90, 1195, 1195, 640};
const float NY[NN] = {335, 335, 335, 170, 170, 470, 470, 155, 470, 470, 185, 500, 185, 500, 505};
const uint8_t BIOME[NK][3] = {{235, 195, 85}, {40, 125, 60}, {232, 188, 108}, {120, 40, 30}, {205, 228, 245}, {40, 140, 155}, {140, 118, 92}, {120, 130, 160}, {80, 44, 112}, {44, 44, 62}};
const int LINKS[][3] = {{0, 7, 20}, {0, 1, -25}, {0, 2, 25}, {0, 9, -20}, {0, 8, 20}, {7, 4, -25}, {7, 3, 25}, {4, 1, 20}, {3, 2, -20}, {1, 5, -25}, {5, 9, 22}, {9, 8, -18}, {8, 6, 22}, {2, 6, -22}};
const int RIFTS[][2] = {{4, 10}, {5, 11}, {3, 12}, {6, 13}, {8, 14}};

static float fl(float a) { return a - floorf(a); }
static float hs(int i) { uint32_t x = (uint32_t)i * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (x & 0xffff) / 65535.f; }
static void qpt(int a, int b, float bend, float t, float& x, float& y) {
    float ax = NX[a], ay = NY[a] - 6, bx = NX[b], by = NY[b] - 6, mx = (ax + bx) / 2, my = (ay + by) / 2, dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy) + 0.01f;
    mx += -dy / l * bend; my += dx / l * bend; float u = 1 - t; x = u * u * ax + 2 * u * t * mx + t * t * bx; y = u * u * ay + 2 * u * t * my + t * t * by;
}
static void gear(float x, float y, float r, float ang, Col c) {
    for (int i = 0; i < 8; i++) { float a = ang + i * 0.7854f; gfx.circle(x + cosf(a) * r, y + sinf(a) * r, r * 0.26f, c); }
    gfx.circle(x, y, r, c); gfx.circle(x, y, r * 0.55f, shade(c, 0.6f)); gfx.circle(x, y, r * 0.2f, shade(c, 1.2f));
}
static void island(float x, float y, float s, float t, Col top, Col rock) {
    gfx.ellipse(x, y + 78 * s, 46 * s, 9 * s, C(0, 10, 30, 70));   // shadow on the sea
    gfx.tri(x - 50 * s, y, x + 50 * s, y, x, y + 48 * s, rock); gfx.tri(x, y, x + 50 * s, y, x, y + 48 * s, shade(rock, 0.72f));
    gfx.ellipse(x, y, 52 * s, 13 * s, top); gfx.ellipse(x, y - 2 * s, 46 * s, 10 * s, shade(top, 1.15f));
    for (int i = 0; i < 3; i++) { float bx = x + (i - 1) * 40 * s + sinf(t * 0.9f + i) * 3 * s, by = y + 56 * s + sinf(t * 1.3f + i * 2) * 4 * s; gfx.circle(bx, by, (4 + i) * s, shade(rock, 0.8f)); }
}
// Landmark of node k, standing on (x, y) with scale s.
static void landmark(int k, float x, float y, float s, float t) {
    switch (k) {
    case 0: {   // Solhaven: golden castle
        for (int i = 0; i < 10; i++) { float a = i * 0.628f + t * 0.15f; gfx.line(x, y - 50 * s, x + cosf(a) * 72 * s, y - 50 * s + sinf(a) * 72 * s, C(255, 225, 120, 38), 3 * s); }
        gfx.circle(x, y - 50 * s, 36 * s, C(255, 225, 120, 40));
        for (int i = -2; i <= 2; i++) { if (!i) continue; float hx = x + i * 25 * s; gfx.rect(hx - 7 * s, y - 12 * s, 14 * s, 12 * s, C(238, 218, 172)); gfx.tri(hx - 9 * s, y - 12 * s, hx, y - 24 * s, hx + 9 * s, y - 12 * s, C(192, 72, 62)); }
        gfx.rect(x - 27 * s, y - 26 * s, 54 * s, 26 * s, C(240, 224, 172)); gfx.rect(x - 27 * s, y - 26 * s, 54 * s, 4 * s, C(255, 242, 196));
        float th[3] = {34, 52, 34}; for (int i = 0; i < 3; i++) { float tx = x + (i - 1) * 31 * s, h = th[i] * s; gfx.rect(tx - 8 * s, y - h, 16 * s, h, C(246, 232, 182)); gfx.tri(tx - 11 * s, y - h, tx, y - h - 20 * s, tx + 11 * s, y - h, C(242, 188, 56)); float w = sinf(t * 3 + i) * 2 * s; gfx.tri(tx, y - h - 20 * s, tx + 12 * s + w, y - h - 16 * s, tx, y - h - 12 * s, C(255, 90, 70)); }
        gfx.rect(x - 6 * s, y - 14 * s, 12 * s, 14 * s, C(92, 62, 42)); gfx.circle(x, y - 14 * s, 6 * s, C(92, 62, 42));
        for (int i = 0; i < 4; i++) { float p = fl(t * 0.3f + i * 0.25f); gfx.circle(x + 50 * s + sinf(p * 6 + i) * 4 * s, y - 24 * s - p * 40 * s, (3 + p * 5) * s, C(235, 235, 240, (int)(110 * (1 - p)))); }
        break; }
    case 1: {   // Elderwild: the great tree
        for (int i = 0; i < 3; i += 2) { float rx = x + (i - 1) * 36 * s; gfx.rect(rx - 3 * s, y - 16 * s, 6 * s, 16 * s, C(90, 62, 42)); gfx.circle(rx, y - 22 * s, 12 * s, C(42, 112, 62)); }
        gfx.quad(x - 12 * s, y, x - 6 * s, y - 46 * s, x + 6 * s, y - 46 * s, x + 12 * s, y, C(108, 74, 50)); gfx.line(x - 10 * s, y, x - 24 * s, y + 3 * s, C(108, 74, 50), 4 * s); gfx.line(x + 10 * s, y, x + 24 * s, y + 3 * s, C(108, 74, 50), 4 * s);
        float cc[5][3] = {{-22, -62, 24}, {22, -62, 24}, {0, -80, 28}, {-8, -52, 22}, {12, -54, 22}}; Col gc[5] = {C(34, 100, 56), C(40, 118, 62), C(50, 138, 72), C(36, 108, 58), C(46, 128, 68)};
        for (int i = 0; i < 5; i++) gfx.circle(x + cc[i][0] * s, y + cc[i][1] * s, cc[i][2] * s, gc[i]);
        for (int i = 0; i < 9; i++) { float a = hs(i) * 6.28f, r = 14 + hs(i + 9) * 24; float bx = x + cosf(a) * r * s, by = y - 66 * s + sinf(a) * r * 0.8f * s; gfx.circle(bx, by, 2.4f * s, i % 2 ? C(255, 170, 210, 140 + (int)(90 * sinf(t * 2 + i))) : C(150, 240, 230, 140 + (int)(90 * sinf(t * 2 + i)))); }
        for (int i = 0; i < 6; i++) { float a = t * 0.8f + i * 1.1f; gfx.circle(x + cosf(a) * (44 + i * 4) * s, y - 38 * s + sinf(a * 1.7f) * 22 * s, 2.2f * s, C(220, 255, 140, 130 + (int)(110 * sinf(t * 3 + i)))); }
        break; }
    case 2: {   // Zahar-Kesh: pyramid under a burning sun
        gfx.circle(x + 34 * s, y - 66 * s, 22 * s, C(255, 200, 80, 60)); gfx.circle(x + 34 * s, y - 66 * s, 13 * s, C(255, 222, 120));
        gfx.tri(x - 52 * s, y, x - 20 * s, y - 34 * s, x + 12 * s, y, C(214, 172, 98)); gfx.tri(x - 36 * s, y, x + 4 * s, y - 62 * s, x + 44 * s, y, C(230, 190, 108)); gfx.tri(x + 4 * s, y - 62 * s, x + 44 * s, y, x + 10 * s, y, C(176, 132, 72));
        gfx.rect(x + 46 * s, y - 36 * s, 5 * s, 36 * s, C(220, 180, 100)); gfx.tri(x + 44 * s, y - 36 * s, x + 48.5f * s, y - 46 * s, x + 53 * s, y - 36 * s, C(255, 210, 90));
        for (int i = 0; i < 2; i++) { float px = x - 56 * s + i * 112 * s; gfx.line(px, y, px + 2 * s, y - 20 * s, C(110, 80, 50), 3 * s); for (int j = 0; j < 4; j++) { float a = -2.4f + j * 0.55f; gfx.line(px + 2 * s, y - 20 * s, px + 2 * s + cosf(a) * 12 * s, y - 20 * s + sinf(a) * 8 * s, C(70, 140, 70), 2.5f * s); } }
        for (int i = 0; i < 8; i++) { float p = fl(t * 0.18f + i * 0.125f); gfx.circle(x - 70 * s + p * 140 * s, y - 8 * s - hs(i) * 26 * s + sinf(p * 9 + i) * 3, 1.8f * s, C(255, 235, 180, (int)(120 * sinf(p * 3.14f)))); }
        break; }
    case 3: {   // Cinderdeep: volcano forge
        gfx.circle(x, y - 58 * s, 34 * s, C(255, 120, 30, 36 + (int)(14 * sinf(t * 2))));
        gfx.quad(x - 50 * s, y, x - 15 * s, y - 58 * s, x + 15 * s, y - 58 * s, x + 50 * s, y, C(74, 46, 44)); gfx.quad(x - 50 * s, y, x - 15 * s, y - 58 * s, x - 2 * s, y - 58 * s, x - 22 * s, y, C(98, 62, 56));
        for (int i = 0; i < 3; i++) { float lx = x + (i - 1) * 8 * s; gfx.line(lx, y - 56 * s, lx + (i - 1) * 18 * s, y - 2 * s, C(255, 140 + i * 30, 40, 200), 2.5f * s); }
        gfx.ellipse(x, y - 58 * s, 17 * s, 6 * s, C(255, 150 + (int)(60 * sinf(t * 3)), 40));
        for (int i = 0; i < 6; i++) { float p = fl(t * 0.22f + i / 6.f); gfx.circle(x + sinf(p * 5 + i) * 10 * s, y - 62 * s - p * 60 * s, (6 + p * 12) * s, C(90, 80, 84, (int)(120 * (1 - p)))); }
        for (int i = 0; i < 8; i++) { float p = fl(t * 0.5f + i * 0.31f); gfx.circle(x + (hs(i) - 0.5f) * 40 * s * p, y - 60 * s - p * 70 * s, 1.8f * s, C(255, 170, 60, (int)(220 * (1 - p)))); }
        gfx.rect(x - 70 * s, y - 14 * s, 18 * s, 14 * s, C(70, 56, 56)); gfx.rect(x - 64 * s, y - 28 * s, 6 * s, 14 * s, C(56, 44, 44)); gfx.circle(x - 61 * s, y - 28 * s - fl(t * 0.3f) * 14 * s, 4 * s, C(120, 110, 110, 90));
        break; }
    case 4: {   // Frostmarch: ice spires and aurora
        for (int j = 0; j < 3; j++) for (int i = 0; i < 12; i++) { float ax = x - 56 * s + i * 10 * s; gfx.line(ax, y - (86 + j * 7) * s + sinf(t * 0.9f + i * 0.5f + j) * 4 * s, ax + 10 * s, y - (86 + j * 7) * s + sinf(t * 0.9f + (i + 1) * 0.5f + j) * 4 * s, j == 1 ? C(120, 255, 190, 56) : C(130, 190, 255, 44), 5 * s); }
        gfx.rect(x - 38 * s, y - 14 * s, 76 * s, 14 * s, C(190, 214, 235));
        gfx.tri(x - 36 * s, y, x - 25 * s, y - 50 * s, x - 14 * s, y, C(176, 210, 240)); gfx.tri(x - 25 * s, y - 50 * s, x - 14 * s, y, x - 21 * s, y, C(130, 170, 215));
        gfx.tri(x - 15 * s, y, x, y - 78 * s, x + 15 * s, y, C(214, 238, 255)); gfx.tri(x, y - 78 * s, x + 15 * s, y, x + 4 * s, y, C(150, 190, 232));
        gfx.tri(x + 14 * s, y, x + 26 * s, y - 54 * s, x + 38 * s, y, C(180, 214, 242)); gfx.tri(x + 26 * s, y - 54 * s, x + 38 * s, y, x + 30 * s, y, C(132, 172, 218));
        for (int i = 0; i < 12; i++) { float p = fl(t * 0.15f + i * 0.083f); gfx.circle(x - 60 * s + hs(i) * 120 * s + sinf(p * 8 + i) * 4 * s, y - 90 * s + p * 96 * s, 1.7f * s, C(255, 255, 255, 170)); }
        break; }
    case 5: {   // Tidehollow: sunken domes
        gfx.ellipse(x, y - 4 * s, 62 * s, 18 * s, C(30, 130, 150, 190)); gfx.ellipse(x, y - 4 * s, 50 * s, 13 * s, C(60, 170, 185, 150));
        float dr[3][3] = {{-28, 14, 13}, {0, 20, 17}, {28, 12, 12}}; for (int i = 0; i < 3; i++) { float dx = x + dr[i][0] * s, dh = dr[i][1] * s, dw = dr[i][2] * s; gfx.rect(dx - dw, y - dh - 8 * s, dw * 2, dh, C(214, 232, 238, 220)); gfx.ellipse(dx, y - dh - 8 * s, dw, dh * 0.8f, C(232, 244, 248, 230)); gfx.ellipse(dx - dw * 0.3f, y - dh - 12 * s, dw * 0.3f, dh * 0.25f, C(255, 255, 255, 150)); }
        for (int i = 0; i < 4; i++) { float cx2 = x - 44 * s + i * 30 * s; gfx.tri(cx2 - 4 * s, y - 2 * s, cx2, y - 16 * s - hs(i) * 8 * s, cx2 + 4 * s, y - 2 * s, C(240, 120, 150)); }
        gfx.line(x + 4 * s, y - 40 * s, x + 4 * s, y - 56 * s, C(210, 230, 240), 2 * s);
        for (int i = 0; i < 7; i++) { float p = fl(t * 0.3f + i * 0.14f); gfx.circle(x - 40 * s + hs(i + 3) * 80 * s + sinf(p * 10 + i) * 3 * s, y - 10 * s - p * 52 * s, (1.6f + hs(i) * 1.6f) * s, C(220, 245, 255, (int)(150 * (1 - p)))); }
        gfx.ring(x, y - 4 * s, (fl(t * 0.35f)) * 56 * s, 1.5f, C(230, 250, 255, (int)(120 * (1 - fl(t * 0.35f)))));
        break; }
    case 6: {   // Cogspire: gear city
        gfx.rect(x - 48 * s, y - 22 * s, 96 * s, 22 * s, C(120, 92, 62)); gfx.rect(x - 48 * s, y - 22 * s, 96 * s, 3 * s, C(170, 130, 80));
        for (int i = 0; i < 6; i++) gfx.rect(x - 42 * s + i * 15 * s, y - 14 * s, 6 * s, 6 * s, (int)(t * 2 + i) % 5 ? C(255, 210, 120) : C(90, 70, 50));
        gfx.rect(x - 36 * s, y - 46 * s, 10 * s, 24 * s, C(100, 76, 54)); gfx.rect(x + 28 * s, y - 40 * s, 10 * s, 18 * s, C(100, 76, 54));
        for (int i = 0; i < 5; i++) { float p = fl(t * 0.28f + i * 0.2f); gfx.circle(x - 31 * s + sinf(p * 5 + i) * 5 * s, y - 50 * s - p * 40 * s, (4 + p * 7) * s, C(230, 230, 235, (int)(130 * (1 - p)))); gfx.circle(x + 33 * s + sinf(p * 5 + i) * 4 * s, y - 44 * s - p * 34 * s, (3 + p * 6) * s, C(230, 230, 235, (int)(110 * (1 - p)))); }
        gfx.rect(x - 8 * s, y - 70 * s, 16 * s, 48 * s, C(150, 114, 74)); gfx.circle(x, y - 60 * s, 11 * s, C(236, 226, 196)); gfx.ring(x, y - 60 * s, 11 * s, 2, C(90, 66, 44));
        gfx.line(x, y - 60 * s, x + cosf(t * 0.8f) * 8 * s, y - 60 * s + sinf(t * 0.8f) * 8 * s, C(40, 30, 24), 2 * s); gfx.line(x, y - 60 * s, x + cosf(t * 0.07f) * 5 * s, y - 60 * s + sinf(t * 0.07f) * 5 * s, C(40, 30, 24), 2.5f * s);
        gfx.tri(x - 10 * s, y - 70 * s, x, y - 84 * s, x + 10 * s, y - 70 * s, C(190, 70, 50));
        gear(x - 28 * s, y - 24 * s, 17 * s, t * 0.6f, C(200, 152, 62)); gear(x + 14 * s, y - 36 * s, 12 * s, -t * 0.9f + 0.4f, C(176, 134, 58));
        break; }
    case 7: {   // Stormcrest: floating peaks, lightning
        gfx.tri(x - 36 * s, y, x - 20 * s, y - 52 * s, x - 4 * s, y, C(118, 126, 152)); gfx.tri(x - 12 * s, y, x + 8 * s, y - 78 * s, x + 28 * s, y, C(140, 148, 176)); gfx.tri(x + 8 * s, y - 78 * s, x + 28 * s, y, x + 14 * s, y, C(98, 106, 136)); gfx.tri(x + 14 * s, y, x + 30 * s, y - 50 * s, x + 46 * s, y, C(124, 132, 160));
        gfx.tri(x + 2 * s, y - 62 * s, x + 8 * s, y - 78 * s, x + 14 * s, y - 62 * s, C(240, 246, 255)); gfx.tri(x - 25 * s, y - 40 * s, x - 20 * s, y - 52 * s, x - 15 * s, y - 40 * s, C(240, 246, 255));
        for (int i = 0; i < 2; i++) { float fx = x + (i ? 52 : -52) * s, fy = y - 64 * s + sinf(t * 1.1f + i * 2) * 4 * s; gfx.tri(fx - 8 * s, fy, fx, fy + 14 * s, fx + 8 * s, fy, C(120, 128, 156)); gfx.rect(fx - 8 * s, fy - 4 * s, 16 * s, 4 * s, C(96, 150, 110)); }
        for (int i = 0; i < 6; i++) gfx.circle(x - 40 * s + i * 16 * s + sinf(t * 0.5f + i) * 3 * s, y - 100 * s + (i % 2) * 6 * s, (14 + (i % 3) * 3) * s, C(58, 62, 84, 235));
        float ph = fl(t * 0.42f); if (ph < 0.14f) { float bx = x + 6 * s, by = y - 94 * s; for (int i = 0; i < 5; i++) { float nx = bx + (hs(i + (int)(t * 0.42f) * 7) - 0.5f) * 22 * s, ny = by + (i + 1) * 15 * s; gfx.line(bx, by, nx, ny, C(255, 250, 190), 3 * s); bx = nx; by = ny; } gfx.circle(x, y - 60 * s, 60 * s, C(255, 255, 220, 36)); }
        for (int i = 0; i < 10; i++) { float p = fl(t * 1.3f + i * 0.1f); float rx = x - 38 * s + hs(i) * 76 * s; gfx.line(rx, y - 90 * s + p * 70 * s, rx - 3 * s, y - 80 * s + p * 70 * s, C(170, 200, 255, 120), 1.5f); }
        break; }
    case 8: {   // Nightveil: gothic court under a pale moon
        gfx.circle(x + 26 * s, y - 72 * s, 28 * s, C(200, 190, 255, 34)); gfx.circle(x + 26 * s, y - 72 * s, 19 * s, C(236, 232, 255)); gfx.circle(x + 31 * s, y - 75 * s, 16 * s, C(60, 40, 94));
        gfx.rect(x - 32 * s, y - 24 * s, 64 * s, 24 * s, C(58, 36, 86)); float th[3] = {50, 70, 46}, xs[3] = {-32, 0, 32};
        for (int i = 0; i < 3; i++) { float tx = x + xs[i] * s, h = th[i] * s; gfx.rect(tx - 7 * s, y - h, 14 * s, h, C(70, 44, 102)); gfx.tri(tx - 10 * s, y - h, tx, y - h - 26 * s, tx + 10 * s, y - h, C(44, 26, 70)); gfx.tri(tx, y - h - 26 * s, tx + 10 * s, y - h, tx + 3 * s, y - h, C(34, 20, 56)); gfx.rect(tx - 2 * s, y - h + 10 * s, 4 * s, 8 * s, (int)(t * 3 + i * 2) % 7 ? C(255, 200, 90) : C(120, 80, 60)); }
        gfx.rect(x - 5 * s, y - 14 * s, 10 * s, 14 * s, C(20, 10, 34));
        for (int i = 0; i < 3; i++) { float a = t * 0.9f + i * 2.1f, bx = x + cosf(a) * (46 + i * 8) * s, by = y - 60 * s + sinf(a * 1.3f) * 14 * s, fw = sinf(t * 12 + i) * 4 * s; gfx.line(bx - 6 * s, by + fw, bx, by, C(20, 12, 30), 2 * s); gfx.line(bx + 6 * s, by + fw, bx, by, C(20, 12, 30), 2 * s); }
        for (int i = 0; i < 4; i++) gfx.ellipse(x - 40 * s + fl(t * 0.05f + i * 0.25f) * 80 * s, y - 2 * s, 24 * s, 6 * s, C(150, 110, 200, 46));
        break; }
    case 9: {   // Hollowdeep: the chasm and its ruined gate
        gfx.ellipse(x, y - 4 * s, 60 * s, 20 * s, C(14, 12, 22)); gfx.ellipse(x, y - 4 * s, 48 * s, 14 * s, C(24, 20, 40)); gfx.ellipse(x, y - 3 * s, 32 * s, 9 * s, C(8, 6, 14));
        gfx.ellipse(x, y - 3 * s, 40 * s, 11 * s, C(110, 190, 255, (int)(26 + 14 * sinf(t * 1.5f))));
        for (int i = 0; i < 12; i++) { float a = i * 0.5236f + hs(i) * 0.3f, r0 = 52 * s, r1 = (66 + hs(i + 5) * 22) * s; float x0 = x + cosf(a) * r0, y0 = y - 4 * s + sinf(a) * r0 * 0.34f, x1 = x + cosf(a + 0.08f) * r1, y1 = y - 4 * s + sinf(a + 0.08f) * r1 * 0.34f; gfx.line(x0, y0, x1, y1, C(10, 8, 16), 2.5f * s); }
        gfx.rect(x - 28 * s, y - 52 * s, 9 * s, 50 * s, C(176, 170, 164)); gfx.rect(x + 19 * s, y - 40 * s, 9 * s, 38 * s, C(160, 154, 150)); gfx.rect(x - 28 * s, y - 56 * s, 42 * s, 7 * s, C(190, 184, 176));
        gfx.line(x - 10 * s, y - 49 * s, x - 10 * s, y - 30 * s + sinf(t * 1.4f) * 2 * s, C(110, 104, 100), 2 * s);
        for (int i = 0; i < 7; i++) { float p = fl(t * 0.25f + i * 0.143f); gfx.circle(x - 30 * s + hs(i + 2) * 60 * s + sinf(p * 7 + i) * 6 * s, y - 6 * s - p * 70 * s, (4 + p * 4) * s, C(140, 215, 255, (int)(110 * (1 - p)))); }
        break; }
    case 10: {   // Archive: tower of books
        island(x, y, s, t, C(96, 86, 130), C(76, 64, 100)); Col bc[6] = {C(180, 60, 70), C(70, 90, 170), C(200, 170, 70), C(80, 140, 110), C(150, 80, 160), C(210, 120, 60)};
        float ww[6] = {38, 32, 36, 28, 30, 22}; float hh = 0; for (int i = 0; i < 6; i++) { gfx.rect(x - ww[i] / 2 * s + (i % 2 ? 3 : -3) * s, y - hh - 9 * s, ww[i] * s, 9 * s, bc[i]); gfx.rect(x - ww[i] / 2 * s + (i % 2 ? 3 : -3) * s, y - hh - 9 * s, ww[i] * s, 2 * s, shade(bc[i], 1.3f)); hh += 9 * s; }
        gfx.tri(x - 12 * s, y - hh, x, y - hh - 22 * s, x + 12 * s, y - hh, C(230, 200, 90)); gfx.circle(x, y - hh - 26 * s, 3 * s, C(255, 255, 210, 200));
        for (int i = 0; i < 8; i++) { float p = fl(t * 0.2f + i * 0.125f), a = t * 1.5f + i; float px = x + sinf(p * 6 + i) * 34 * s, py = y - 8 * s - p * 90 * s; gfx.quad(px - 4 * s * cosf(a), py - 3 * s, px + 4 * s * cosf(a), py - 3 * s, px + 4 * s * cosf(a), py + 3 * s, px - 4 * s * cosf(a), py + 3 * s, C(255, 250, 220, (int)(200 * (1 - p)))); }
        break; }
    case 11: {   // Drowned Stars: a whirlpool of stars
        island(x, y, s, t, C(40, 80, 150), C(40, 56, 96));
        for (int r = 0; r < 4; r++) { float rr = (12 + r * 10) * s, a0 = t * (1.4f - r * 0.25f) + r; int n = 14; for (int i = 0; i < n; i++) { float a = a0 + i * 0.28f, b = a0 + (i + 1) * 0.28f; gfx.line(x + cosf(a) * rr * 1.8f, y - 2 * s + sinf(a) * rr * 0.42f, x + cosf(b) * rr * 1.8f, y - 2 * s + sinf(b) * rr * 0.42f, C(150 + r * 20, 200, 255, 190 - r * 30), 2); } }
        for (int i = 0; i < 12; i++) { float a = t * 0.6f + i * 0.52f, r = (0.3f + fl(hs(i) + t * 0.08f)) * 60 * s; gfx.circle(x + cosf(a) * r * 1.2f, y - 20 * s - fl(t * 0.12f + hs(i)) * 70 * s, 1.6f * s, C(255, 255, 220, 120 + (int)(100 * sinf(t * 3 + i)))); }
        gfx.tri(x - 6 * s, y - 14 * s, x, y - 46 * s, x + 6 * s, y - 14 * s, C(190, 230, 255, 200)); gfx.star(x, y - 56 * s, 7 * s, C(255, 250, 200), 5);
        break; }
    case 12: {   // First Fire: the flame that started everything
        island(x, y, s, t, C(120, 56, 38), C(80, 44, 36)); gfx.quad(x - 14 * s, y, x - 8 * s, y - 40 * s, x + 8 * s, y - 40 * s, x + 14 * s, y, C(66, 38, 34));
        gfx.circle(x, y - 70 * s, 40 * s, C(255, 130, 40, 40 + (int)(14 * sinf(t * 4))));
        float j = sinf(t * 9) * 3 * s, j2 = sinf(t * 7 + 1) * 3 * s; gfx.tri(x - 22 * s, y - 40 * s, x + j, y - 112 * s, x + 22 * s, y - 40 * s, C(230, 70, 30)); gfx.tri(x - 15 * s, y - 40 * s, x + j2, y - 98 * s, x + 15 * s, y - 40 * s, C(255, 150, 40)); gfx.tri(x - 9 * s, y - 40 * s, x + j, y - 80 * s, x + 9 * s, y - 40 * s, C(255, 220, 110)); gfx.tri(x - 4 * s, y - 40 * s, x, y - 62 * s, x + 4 * s, y - 40 * s, C(255, 255, 230));
        for (int i = 0; i < 9; i++) { float p = fl(t * 0.5f + i * 0.11f); gfx.circle(x + sinf(p * 6 + i * 2) * 26 * s, y - 50 * s - p * 70 * s, 1.8f * s, C(255, 190, 70, (int)(230 * (1 - p)))); }
        break; }
    case 13: {   // Mirror Court: crystals and their reflections
        island(x, y, s, t, C(150, 170, 200), C(100, 110, 140)); float hx[3] = {-20, 0, 21}, hh[3] = {52, 76, 46}; Col cc[3] = {C(170, 220, 245), C(205, 235, 255), C(160, 210, 240)};
        for (int i = 0; i < 3; i++) { float cx2 = x + hx[i] * s, h = hh[i] * s; gfx.quad(cx2 - 9 * s, y, cx2 - 5 * s, y - h, cx2 + 5 * s, y - h, cx2 + 9 * s, y, cc[i]); gfx.tri(cx2 - 5 * s, y - h, cx2, y - h - 12 * s, cx2 + 5 * s, y - h, shade(cc[i], 1.1f)); gfx.tri(cx2 - 9 * s, y + 1, cx2, y + h * 0.4f, cx2 + 9 * s, y + 1, alpha(cc[i], 70)); }
        float sw = fl(t * 0.4f); gfx.quad(x - 40 * s + sw * 90 * s, y - 70 * s, x - 30 * s + sw * 90 * s, y - 70 * s, x - 52 * s + sw * 90 * s, y, x - 62 * s + sw * 90 * s, y, C(255, 255, 255, (int)(110 * sinf(sw * 3.14f))));
        for (int i = 0; i < 5; i++) gfx.star(x + (hs(i) - 0.5f) * 80 * s, y - 20 * s - hs(i + 7) * 60 * s, (2 + 1.6f * sinf(t * 3 + i * 2)) * s, C(255, 255, 255, 190), 4);
        break; }
    default: {   // 14 Unmaker's Throne: the void at the end of everything
        island(x, y, s, t, C(32, 24, 44), C(30, 22, 38));
        for (int i = 0; i < 14; i++) { float p = fl(t * 0.22f + i / 14.f), a = t * 1.6f + i * 0.9f, r = (1 - p) * 70 * s; gfx.circle(x + cosf(a) * r, y - 70 * s + sinf(a) * r * 0.6f, (1 + p * 2.4f) * s, C(150, 30, 70, (int)(180 * p))); }
        gfx.quad(x - 13 * s, y, x - 6 * s, y - 84 * s, x + 6 * s, y - 84 * s, x + 13 * s, y, C(20, 14, 28)); gfx.tri(x - 6 * s, y - 84 * s, x, y - 104 * s, x + 6 * s, y - 84 * s, C(30, 20, 40));
        for (int i = -1; i <= 1; i += 2) { gfx.tri(x + i * 14 * s, y, x + i * 26 * s, y - 46 * s, x + i * 32 * s, y, C(26, 18, 34)); }
        for (int i = 0; i < 3; i++) gfx.line(x + (i - 1) * 3 * s, y - 6 * s, x + (i - 1) * 2 * s, y - 80 * s, C(230, 40, 80, 120 + (int)(100 * sinf(t * 2 + i))), 1.6f * s);
        gfx.ellipse(x, y - 92 * s, 11 * s, 6 * s + 1.5f * sinf(t * 1.5f), C(220, 30, 70)); gfx.ellipse(x, y - 92 * s, 3 * s, 6 * s, C(10, 4, 10));
        break; }
    }
}
// ground scatter used while painting the static terrain
static void scatter(int k, float cx, float cy, float rx, float ry) {
    int cnt[NK] = {34, 80, 26, 20, 46, 18, 30, 18, 32, 14}; for (int i = 0; i < cnt[k]; i++) {
        float a = hs(k * 977 + i * 3) * 6.2832f, r = sqrtf(hs(k * 977 + i * 3 + 1)) * 0.92f; float x = cx + cosf(a) * rx * r, y = cy + sinf(a) * ry * r; float dx = x - NX[k], dy = y - NY[k]; if (dx * dx + dy * dy < 72.f * 72.f) continue; float q = hs(k * 977 + i * 3 + 2);
        switch (k) {
        case 0: if (i < 22) { Col fc = (i % 2) ? C(214, 186, 90) : C(150, 176, 90); gfx.rect(x - 9, y - 5, 18, 10, alpha(fc, 210)); gfx.rect(x - 9, y - 5, 18, 2, C(255, 255, 255, 40)); } else { gfx.circle(x, y, 6, C(70, 130, 70)); gfx.circle(x - 1, y - 2, 4, C(100, 160, 84)); } break;
        case 1: gfx.ellipse(x + 3, y + 6, 10, 4, C(0, 30, 10, 60)); gfx.circle(x, y, 8 + q * 5, C(26 + (int)(q * 18), 90 + (int)(q * 30), 50)); gfx.circle(x - 2, y - 3, 5 + q * 3, C(46, 128 + (int)(q * 30), 70)); break;
        case 2: gfx.line(x - 22, y, x - 8, y - 5, C(250, 214, 140, 150), 3); gfx.line(x - 8, y - 5, x + 8, y, C(190, 140, 70, 120), 2); gfx.line(x + 8, y, x + 24, y - 4, C(250, 214, 140, 140), 3); break;
        case 3: if (i < 14) { gfx.tri(x - 11, y + 6, x, y - 10 - q * 8, x + 11, y + 6, C(54, 34, 34)); gfx.tri(x, y - 10 - q * 8, x + 11, y + 6, x + 3, y + 6, C(36, 22, 24)); } else gfx.line(x, y, x + 18, y + 9, C(255, 130, 40, 200), 2); break;
        case 4: if (i < 12) { gfx.tri(x - 14, y + 7, x, y - 14 - q * 8, x + 14, y + 7, C(160, 186, 214)); gfx.tri(x - 4, y - 8 - q * 8, x, y - 14 - q * 8, x + 4, y - 8 - q * 8, C(255, 255, 255)); } else { gfx.tri(x - 4, y + 4, x, y - 8, x + 4, y + 4, C(236, 246, 255)); gfx.rect(x - 0.5f, y + 3, 1, 3, C(90, 80, 80)); } break;
        case 5: if (i < 8) gfx.ellipse(x, y, 18, 7, C(30, 140, 160, 130)); else { gfx.circle(x, y, 3, C(240, 130, 160)); gfx.circle(x + 4, y + 2, 2, C(250, 170, 190)); } break;
        case 6: if (i < 18) { gfx.rect(x - 7, y - 5, 14, 10, C(112, 92, 72)); gfx.rect(x - 7, y - 5, 14, 2, C(150, 124, 94)); } else gfx.rect(x - 1, y - 12, 3, 12, C(90, 74, 62)); break;
        case 7: gfx.tri(x - 14, y + 7, x, y - 18 - q * 10, x + 14, y + 7, C(100, 108, 136)); gfx.tri(x, y - 18 - q * 10, x + 14, y + 7, x + 4, y + 7, C(76, 84, 112)); gfx.tri(x - 3, y - 12 - q * 10, x, y - 18 - q * 10, x + 3, y - 12 - q * 10, C(240, 246, 255)); break;
        case 8: gfx.line(x, y + 6, x, y - 12, C(20, 12, 30), 2); gfx.line(x, y - 6, x + 6, y - 12, C(20, 12, 30), 1.5f); gfx.line(x, y - 3, x - 6, y - 9, C(20, 12, 30), 1.5f); if (i % 4 == 0) gfx.ellipse(x, y + 4, 22, 7, C(140, 100, 190, 40)); break;
        default: { float l0 = 22 + q * 22, a2 = a + 0.4f; gfx.line(x, y, x + cosf(a2) * l0, y + sinf(a2) * l0 * 0.5f, C(8, 8, 14), 2.5f); gfx.circle(x, y, 1.5f, C(210, 210, 200)); break; }
        }
    }
}

struct World : Screen {
    int tipTopic() const override { return tutorialWorldTopic(); }
    int sel = 0, actView = 0; SDL_Texture* tex = nullptr; bool painted = false;
    float rec = 0, tp = 0; int recFor = -1;
    // ---- state helpers
    int chapterOf(int n) const { return n < NK ? n + NK * actView : n + NK; }
    static int unlockAt(int ch) { return ch * STAGES_PER_REGION; }
    bool nodeUnlocked(int n) const { return G.cleared >= unlockAt(n < NK ? n : n + NK); }   // Act I / Outer; Act II is checked per chapter
    static int progress(int ch) { return clampv(G.cleared - ch * STAGES_PER_REGION, 0, STAGES_PER_REGION); }
    bool corrupted(int k) const { return G.cleared >= NK * STAGES_PER_REGION && G.cleared < (NK + k + 1) * STAGES_PER_REGION; }
    bool cleansed(int k) const { return G.cleared >= (NK + k + 1) * STAGES_PER_REGION; }
    bool gemKept(int k) const { return G.cleared >= (k + 1) * STAGES_PER_REGION; }
    void enter() override {
        actView = G.cleared >= NK * STAGES_PER_REGION ? 1 : 0; int ch = clampv(G.cleared / STAGES_PER_REGION, 0, (int)DB.chapters.size() - 1); if (G.cleared >= (int)DB.stages.size()) ch = (int)DB.chapters.size() - 1;
        sel = ch < NK ? ch : (ch < 2 * NK ? ch - NK : ch - NK); if (ch >= NK && ch < 2 * NK) actView = 1; Audio::music(MUS_MENU); recFor = -1;
    }
    void resume() override { recFor = -1; }
    ~World() override { if (tex) SDL_DestroyTexture(tex); }
    // ---- static terrain
    void paintTerrain() {
        gfx.grad(0, 0, SCR_W, SCR_H, C(18, 52, 98), C(10, 34, 74));
        for (int i = 0; i < 70; i++) { float x = hs(i * 5) * SCR_W, y = 70 + hs(i * 5 + 1) * 500; gfx.ellipse(x, y, 30 + hs(i * 5 + 2) * 60, 8 + hs(i * 5 + 3) * 14, C(30, 80, 130, 26)); }
        struct T { float cx, cy, rx, ry; } ts[NK]; for (int k = 0; k < NK; k++) { float rx = 138, ry = 92; if (k == 0) { rx = 150; ry = 100; } ts[k] = {NX[k], NY[k] - 20, rx, ry}; }
        const float bridge[][4] = {{470, 300, 150, 80}, {780, 300, 150, 80}, {640, 245, 160, 70}, {640, 420, 190, 70}, {470, 415, 100, 70}, {810, 410, 110, 60}, {330, 260, 100, 80}, {960, 260, 100, 80}};
        for (int pass = 0; pass < 4; pass++) {   // shallows, foam, sand, land
            for (int i = 0; i < 8 + NK; i++) { float cx, cy, rx, ry; if (i < 8) { cx = bridge[i][0]; cy = bridge[i][1]; rx = bridge[i][2]; ry = bridge[i][3]; } else { auto& t = ts[i - 8]; cx = t.cx; cy = t.cy; rx = t.rx; ry = t.ry; }
                if (pass == 0) { gfx.ellipse(cx, cy, rx + 40, ry + 30, C(40, 120, 160, 34)); gfx.ellipse(cx, cy, rx + 24, ry + 18, C(60, 160, 190, 46)); gfx.ellipse(cx, cy, rx + 12, ry + 9, C(90, 200, 215, 70)); }
                else if (pass == 1) gfx.ellipse(cx, cy, rx + 5, ry + 4, C(236, 248, 250, 220));
                else if (pass == 2) gfx.ellipse(cx, cy, rx + 1, ry + 1, C(222, 204, 150));
                else { gfx.ellipse(cx, cy, rx - 4, ry - 3, C(92, 136, 80)); gfx.ellipse(cx, cy - 3, rx - 14, ry - 12, C(104, 150, 88)); } }
        }
        for (int k = 0; k < NK; k++) { Col b = C(BIOME[k][0], BIOME[k][1], BIOME[k][2]); auto& t = ts[k]; for (int L = 0; L < 11; L++) { float sc = 1.02f - L * 0.085f; gfx.ellipse(t.cx, t.cy, (t.rx - 8) * sc, (t.ry - 8) * sc, alpha(b, k == 0 ? 24 : (k == 1 ? 30 : 42))); } }
        // rivers
        const float riv[2][12] = {{470, 215, 520, 275, 500, 350, 450, 420, 400, 480, 380, 540}, {850, 215, 880, 290, 920, 380, 900, 440, 880, 500, 870, 560}};
        for (int r = 0; r < 2; r++) for (int i = 0; i < 5; i++) { gfx.line(riv[r][i * 2], riv[r][i * 2 + 1], riv[r][i * 2 + 2], riv[r][i * 2 + 3], C(60, 140, 200), 7); gfx.line(riv[r][i * 2], riv[r][i * 2 + 1], riv[r][i * 2 + 2], riv[r][i * 2 + 3], C(130, 200, 240), 3); }
        for (int k = 0; k < NK; k++) scatter(k, ts[k].cx, ts[k].cy, ts[k].rx - 14, ts[k].ry - 10);
        // roads
        for (auto& l : LINKS) { float px = 0, py = 0; for (int i = 0; i <= 24; i++) { float x, y; qpt(l[0], l[1], (float)l[2], i / 24.f, x, y); if (i) gfx.line(px, py, x, y, C(120, 86, 52, 200), 5); px = x; py = y; } px = py = 0; for (int i = 0; i <= 24; i++) { float x, y; qpt(l[0], l[1], (float)l[2], i / 24.f, x, y); if (i) gfx.line(px, py, x, y, C(196, 160, 110, 220), 2.5f); px = x; py = y; } }
    }
    void ensureTex() {
        if (painted) return; painted = true; SDL_Renderer* r = gfx.ren;
        tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, SCR_W, SCR_H);
        if (tex) { SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE); SDL_SetRenderTarget(r, tex); SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r); paintTerrain(); SDL_SetRenderTarget(r, nullptr); }
    }
    // ---- input
    void pick(int dx, int dy) {
        float bx = NX[sel], by = NY[sel]; int best = -1; float bs = 1e9f;
        for (int j = 0; j < NN; j++) { if (j == sel) continue; float vx = NX[j] - bx, vy = NY[j] - by, al = vx * dx + vy * dy, pe = fabsf(vx * dy - vy * dx); if (al <= 8) continue; float sc = al + pe * 1.8f; if (sc < bs) { bs = sc; best = j; } }
        if (best >= 0) { sel = best; Audio::play(SFX_MOVE, 0.7f); recFor = -1; }
    }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.rep(B_LEFT)) pick(-1, 0); if (input.rep(B_RIGHT)) pick(1, 0); if (input.rep(B_UP)) pick(0, -1); if (input.rep(B_DOWN)) pick(0, 1);
        if (input.pressed(B_L)) { sel = (sel + NN - 1) % NN; Audio::play(SFX_MOVE, 0.7f); recFor = -1; } if (input.pressed(B_R)) { sel = (sel + 1) % NN; Audio::play(SFX_MOVE, 0.7f); recFor = -1; }
        if (input.pressed(B_Y) && sel < NK) { if (G.cleared >= NK * STAGES_PER_REGION) { actView ^= 1; Audio::play(SFX_MOVE); recFor = -1; } else ui::toast("The Nightmare Tide has not risen yet", ui::cDim); }
        if (input.pressed(B_X)) app.push(makeTeam());
        if (input.pressed(B_A)) { int ch = chapterOf(sel); if (G.cleared < unlockAt(ch)) { ui::toast(strf("Locked - clear stage %d first", unlockAt(ch)), ui::cBad); Audio::play(SFX_ERROR); } else { Audio::play(SFX_OK); app.push(makeCampaign(ch)); } }
    }
    // ---- drawing
    void plaque(int n, bool selected) {
        int ch = chapterOf(n); bool lock = G.cleared < unlockAt(ch); const ChapterDef& cd = DB.chapters[ch]; Col acc = fromArr(DB.regions[cd.region].accent); if (n < NK && actView) acc = lerpC(acc, C(210, 40, 90), 0.5f);
        std::string nm = n < NK ? DB.chapters[n].shortName : cd.shortName; float sz = 16, w = std::max(gfx.textW(nm, sz) + 24, 100.f); float x = NX[n], y = NY[n] + (n < NK ? 9 : 34);
        gfx.rrect(x - w / 2 + 2, y + 3, w, 38, 9, C(0, 0, 0, 90)); gfx.rrect(x - w / 2, y, w, 38, 9, C(12, 12, 28, 225)); gfx.rrectLine(x - w / 2, y, w, 38, 9, selected ? C(255, 255, 255) : alpha(acc, 190), selected ? 3 : 2);
        gfx.text(nm, x, y + 3, sz, lock ? ui::cDim : ui::cText, AL_CENTER); float pf = progress(ch) / (float)STAGES_PER_REGION; ui::bar(x - w / 2 + 10, y + 25, w - 20, 7, lock ? 0.f : pf, lock ? C(70, 70, 90) : (pf >= 1 ? C(255, 210, 80) : acc));
        if (n < NK && gemKept(n)) { float gx = x + w / 2 - 4, gy = y - 2; gfx.quad(gx, gy - 8, gx + 7, gy, gx, gy + 8, gx - 7, gy, fromArr(DB.regions[n].accent)); gfx.quad(gx, gy - 8, gx + 7, gy, gx, gy, gx - 3, gy - 3, C(255, 255, 255, 140)); }
    }
    void draw() override {
        float t = app.time; ensureTex(); if (tex) SDL_RenderCopy(gfx.ren, tex, nullptr, nullptr); else { paintTerrain(); }
        // sea glints and ships
        for (int i = 0; i < 56; i++) { float x = hs(i * 7) * SCR_W, y = 66 + hs(i * 7 + 1) * 512; bool sea = x < 92 || x > 1188 || y > 548 || y < 100; if (!sea) continue; float a = 0.5f + 0.5f * sinf(t * (1.5f + hs(i) * 2) + i); gfx.rect(x, y, 5, 1.5f, C(200, 235, 255, (int)(110 * a))); }
        auto ship = [&](float cx, float cy, float rx, float ry, float sp, float ph, bool vert) { float u = sinf(t * sp + ph), x = vert ? cx + sinf(t * 0.9f + ph) * 3 : cx + u * rx, y = vert ? cy + u * ry : cy + sinf(t * 0.9f + ph) * 2.5f; float dir = cosf(t * sp + ph) >= 0 ? 1.f : -1.f; if (vert) dir = 1;
            gfx.ellipse(x, y + 8, 14, 3, C(0, 20, 40, 60)); gfx.quad(x - 11, y, x + 11, y, x + 8, y + 7, x - 8, y + 7, C(110, 72, 44)); gfx.line(x, y, x, y - 18, C(70, 50, 36), 2); gfx.tri(x, y - 18, x + 11 * dir, y - 4, x, y - 3, C(245, 240, 225)); gfx.tri(x, y - 16, x - 8 * dir, y - 5, x, y - 4, C(225, 220, 205)); };
        ship(1050, 545, 60, 0, 0.3f, 2, false); ship(44, 330, 0, 120, 0.25f, 1, true); ship(1238, 320, 0, 70, 0.22f, 4, true);
        // cloud shadows
        for (int i = 0; i < 5; i++) { float x = fmodf(i * 330.f + t * (7 + i * 1.5f), SCR_W + 400) - 200; gfx.ellipse(x + 30, 150 + i * 90 + 40, 120, 36, C(0, 10, 30, 34)); }
        // road traffic and rift bridges
        for (auto& l : LINKS) { int a = l[0], b = l[1]; bool open = G.cleared >= unlockAt(a) && G.cleared >= unlockAt(b); if (!open) continue; for (int i = 0; i < 3; i++) { float x, y, u = fl(t * 0.06f + i / 3.f + hs(a * 7 + b) ); qpt(a, b, (float)l[2], u, x, y); gfx.circle(x, y, 3.2f, C(255, 214, 110, 235)); gfx.circle(x, y, 6, C(255, 214, 110, 50)); } }
        for (auto& rf : RIFTS) { int a = rf[0], b = rf[1]; bool open = G.cleared >= 320; float px = 0, py = 0; for (int i = 0; i <= 20; i++) { float x, y; qpt(a, b, 0, i / 20.f, x, y); y += sinf(t * 2 + i * 0.7f) * 4; if (i && (i % 2)) gfx.circle(x, y, open ? 2.4f : 1.4f, open ? C(190, 160, 255, 150 + (int)(90 * sinf(t * 3 + i))) : C(120, 110, 160, 70)); px = x; py = y; } (void)px; (void)py; }
        // landmarks, back to front
        int order[NN]; for (int i = 0; i < NN; i++) order[i] = i; std::sort(order, order + NN, [](int a, int b) { return NY[a] < NY[b]; });
        for (int idx = 0; idx < NN; idx++) { int n = order[idx]; bool lock = n < NK ? G.cleared < unlockAt(n) : G.cleared < unlockAt(n + NK); float bob = n >= NK ? sinf(t * 1.2f + n) * 3.f : 0.f; float s = (n == sel ? 1.07f : 1.f) * (n >= NK ? 0.95f : 1.f); float x = NX[n], y = NY[n] + bob;
            if (n >= NK && lock) { island(x, y, 0.95f, t, C(60, 60, 84), C(50, 50, 70)); for (int i = 0; i < 5; i++) gfx.circle(x + sinf(t * 0.4f + i * 1.7f) * 34, y - 14 - i * 8 + cosf(t * 0.3f + i) * 3, 20 - i * 1.4f, C(46, 50, 80, 200)); gfx.text("?", x, y - 44, 34, C(170, 170, 210, 200), AL_CENTER); }
            else { landmark(n, x, y, s, t + n * 3.1f); if (n < NK && lock) { gfx.ellipse(x, y - 34, 78, 54, C(30, 40, 70, 170)); gfx.rrect(x - 11, y - 38, 22, 17, 4, C(200, 200, 220)); gfx.ring(x, y - 40, 7, 3, C(200, 200, 220)); } }
            if (n < NK && !lock) { if (corrupted(n)) { for (int i = 0; i < 6; i++) gfx.ellipse(x + sinf(t * 0.6f + i * 1.3f) * 30, y - 30 - (i % 3) * 14, 56, 26, C(150, 20, 90, 34 + (int)(14 * sinf(t * 1.5f + i)))); for (int i = 0; i < 7; i++) { float p = fl(t * 0.4f + i * 0.14f); gfx.circle(x + (hs(n * 9 + i) - 0.5f) * 90, y - 10 - p * 80, 2.2f, C(255, 60, 120, (int)(200 * (1 - p)))); } }
                else if (cleansed(n)) for (int i = 0; i < 6; i++) { float p = fl(t * 0.3f + i / 6.f); gfx.star(x + (hs(n * 5 + i) - 0.5f) * 80, y - 10 - p * 70, 3.2f, C(255, 240, 150, (int)(220 * (1 - p))), 4); } }
            if (n == sel) { gfx.ellipse(x, y + 3, 64 * s, 15 * s, C(255, 255, 255, 30 + (int)(26 * sinf(t * 5)))); gfx.ring(x, y + 3, 40 * s + sinf(t * 4) * 3, 2.5f, C(255, 255, 255, 190)); float ay = y - (n >= NK ? 150 : 128) * s + sinf(t * 5) * 5; gfx.tri(x - 11, ay, x + 11, ay, x, ay + 15, C(255, 255, 255)); gfx.tri(x - 8, ay + 1, x + 8, ay + 1, x, ay + 11, C(255, 210, 90)); } }
        for (int n = 0; n < NN; n++) plaque(n, n == sel);
        // atmosphere: Nightmare Tide haze, clouds, birds, day tint
        if (G.cleared >= NK * STAGES_PER_REGION && G.cleared < 2 * NK * STAGES_PER_REGION) { float k = 1 - (G.cleared - NK * STAGES_PER_REGION) / (float)(NK * STAGES_PER_REGION); gfx.rect(0, 64, SCR_W, SCR_H - 64, C(80, 0, 50, (int)(46 * k + 12))); for (int i = 0; i < 8; i++) { float x = fmodf(i * 190.f + t * 14, SCR_W + 200) - 100; gfx.ellipse(x, 100 + (i * 67) % 440, 120, 22, C(120, 20, 90, 30)); } }
        for (int i = 0; i < 6; i++) { float cx = fmodf(i * 270.f + t * (9 + i * 1.7f), SCR_W + 320) - 160, cy = 96 + (i * 83) % 440 + sinf(t * 0.2f + i) * 6; for (int j = 0; j < 5; j++) gfx.circle(cx + (j - 2) * 22, cy + ((j % 2) ? 5 : -2), 17 - fabsf(j - 2) * 2.5f, C(255, 255, 255, 52)); }
        for (int f = 0; f < 2; f++) for (int i = 0; i < 5; i++) { float u = fl(t * 0.012f + f * 0.5f), bx = -60 + u * (SCR_W + 120) + i * 20 * (f ? -1 : 1), by = 120 + f * 260 + i * 9 + sinf(t * 0.5f + i + f * 3) * 18, fw = sinf(t * 9 + i * 1.3f) * 3.5f; gfx.line(bx - 6, by + fw, bx, by, C(30, 28, 44, 190), 1.6f); gfx.line(bx + 6, by + fw, bx, by, C(30, 28, 44, 190), 1.6f); }
        float dayk = sinf(t * 0.04f); gfx.rect(0, 64, SCR_W, SCR_H - 64, dayk > 0 ? C(255, 190, 110, (int)(dayk * 20)) : C(40, 60, 140, (int)(-dayk * 28)));
        gfx.gradH(0, 64, 60, SCR_H - 64, C(0, 0, 0, 90), C(0, 0, 0, 0)); gfx.gradH(SCR_W - 60, 64, 60, SCR_H - 64, C(0, 0, 0, 0), C(0, 0, 0, 90));
        // UI
        int gems = 0; for (int k = 0; k < NK; k++) gems += gemKept(k) ? 1 : 0; ui::header("World Map", strf("Stage %d / %d   -   Genesis Gems %d / %d", std::min(G.cleared, (int)DB.stages.size()), (int)DB.stages.size(), gems, NK)); ui::resBar();
        gfx.text("Genesis Gems", 190, 558, 15, ui::cDim, AL_LEFT); for (int k = 0; k < NK; k++) { float gx = 322 + k * 25, gy = 567; Col ac = fromArr(DB.regions[k].accent); if (gemKept(k)) { gfx.circle(gx, gy, 11, alpha(ac, 50)); gfx.quad(gx, gy - 9, gx + 8, gy, gx, gy + 9, gx - 8, gy, ac); gfx.quad(gx, gy - 9, gx + 8, gy, gx, gy, gx - 3, gy - 3, C(255, 255, 255, 150)); } else { gfx.quad(gx, gy - 8, gx + 7, gy, gx, gy + 8, gx - 7, gy, C(30, 30, 50, 200)); } }
        info();
        ui::hints({{B_A, "Travel"}, {B_X, "Team"}, {B_Y, "Act I / II"}, {B_L, "Prev"}, {B_R, "Next"}, {B_B, "Back"}});
    }
    void info() {
        int ch = chapterOf(sel); const ChapterDef& cd = DB.chapters[ch]; const RegionDef& rd = DB.regions[cd.region]; bool lock = G.cleared < unlockAt(ch); bool nm = cd.kind == 1; Col acc = fromArr(rd.accent); if (nm) acc = lerpC(acc, C(210, 40, 90), 0.5f);
        float px = 40, py = 586, pw = 1200, ph = 102; ui::panel(px, py, pw, ph, acc, 235);
        gfx.textShadow(cd.name, px + 20, py + 8, gfx.fitSize(cd.name, 28, 380), ui::cGold);
        std::string sub = cd.kind == 0 ? strf("Act I  -  Kingdom %d of %d", ch + 1, NK) : (cd.kind == 1 ? strf("Act II  -  Nightmare Tide  -  %d of %d", ch - NK + 1, NK) : strf("Act III  -  Outer Reaches  -  Realm %d of 5", ch - 2 * NK + 1)); gfx.text(sub, px + 20, py + 38, 16, ui::cDim);
        int pr = progress(ch); std::string st = lock ? strf("Locked  -  clear stage %d first", unlockAt(ch)) : (pr >= STAGES_PER_REGION ? (cd.kind == 0 ? "Gem recovered" : "Cleared") : strf("In progress  -  %d / %d stages", pr, STAGES_PER_REGION)); gfx.text(st, px + 20, py + 58, 17, lock ? ui::cBad : (pr >= STAGES_PER_REGION ? ui::cGood : ui::cGold));
        if (sel < NK && G.cleared >= NK * STAGES_PER_REGION) gfx.text(actView ? "Showing: Nightmare Tide  (Y)" : "Showing: Act I  (Y)", px + 20, py + 80, 14, ui::cDim);
        // guardian / gem / power
        std::string bn = "?"; for (auto& e : DB.enemies) if (e.id == cd.boss) { bn = e.name; break; }
        float mx = px + 420; gfx.text("Guardian", mx, py + 10, 15, ui::cDim); gfx.text(gfx.fit(bn, 17, 330), mx, py + 28, 17, ui::cText);
        if (cd.kind == 0) { gfx.text(gfx.fit(strf("Gem: %s %s", rd.gem.c_str(), gemKept(ch) ? "(recovered)" : "(guarded)"), 16, 330), mx, py + 50, 16, gemKept(ch) ? ui::cGood : ui::cGold); }
        else gfx.text(cd.kind == 1 ? "No gem - cleanse the kingdom" : "The gems' light shows the way", mx, py + 50, 15, ui::cDim);
        if (!lock) { if (recFor != chapterOf(sel) * 100 + (int)G.cleared) { recFor = chapterOf(sel) * 100 + (int)G.cleared; int si = ch * STAGES_PER_REGION + clampv(G.cleared - ch * STAGES_PER_REGION, 0, STAGES_PER_REGION - 1); Encounter e = E::campaign(si, G.teams[G.activeTeam]); rec = (float)e.recPower; tp = (float)e.teamPower; }
            gfx.text(strf("Power %s / %s", fmtNum(tp).c_str(), fmtNum(rec).c_str()), mx, py + 72, 16, tp >= rec ? ui::cGood : (tp >= rec * 0.75f ? ui::cGold : ui::cBad)); }
        // lore
        gfx.wrap(cd.lore, px + 780, py + 10, 400, 15, ui::cText, 19, 4);
    }
};
}
Screen* makeWorld() { return new World; }
void drawLandmark(int k, float x, float y, float s, float t) { landmark(k, x, y, s, t); }
