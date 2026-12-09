#include "battlefield.h"
#include "../data/defs.h"
#include <functional>
static float H1(int i, int s = 0) { uint32_t x = (uint32_t)(i * 7919 + s * 104729 + 13) * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (x & 0xFFFF) / 65535.f; }
struct CamSave { float cx, cy, z; bool on; };
static CamSave saveCam() { return {gfx.camX, gfx.camY, gfx.zoom, gfx.camOn}; }
static void layerCam(const CamSave& c, float depth) {   // depth 0 = infinitely far, 1 = ground plane
    float z = 1 + (c.z - 1) * depth, cx = SCR_W / 2.f + (c.cx - SCR_W / 2.f) * depth, cy = SCR_H / 2.f + (c.cy - SCR_H / 2.f) * depth; gfx.camX = cx; gfx.camY = cy; gfx.zoom = z; }
static void restoreCam(const CamSave& c) { gfx.camX = c.cx; gfx.camY = c.cy; gfx.zoom = c.z; gfx.camOn = c.on; }
static SDL_Texture* g_cache[10][2]; static const int CW = 1880, CH_WALL = 760, CH_FLOOR = 520; static const float C_X0 = -300, C_Y_WALL = -260, C_Y_FLOOR = 424;
static SDL_Texture* mkTex(int w, int h) { SDL_Texture* t = SDL_CreateTexture(gfx.ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h); if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest); } return t; }
static void glow(float x, float y, float r, Col c, int a) { for (int i = 8; i >= 1; i--) { float k = i / 8.f; gfx.circle(x, y, r * k, alpha(c, (int)(a * (1 - k) * 0.5f + a * 0.05f))); } }
static void arch(float x, float w, float top, float bot, Col c) {   // rectangle with a round (or pointed) top
    SDL_FPoint q[40]; int n = 0; q[n++] = {x - w / 2, bot}; q[n++] = {x - w / 2, top + w * 0.5f}; for (int i = 1; i < 14; i++) { float a = 3.14159265f + 3.14159265f * i / 14; float yy = top + w * 0.5f + sinf(a) * w * 0.62f; q[n++] = {x + cosf(a) * w / 2, yy}; } q[n++] = {x + w / 2, top + w * 0.5f}; q[n++] = {x + w / 2, bot}; gfx.shape(q, n, c); }
static void window(float x, float w, float top, float bot, Col frame, Col glass1, Col glass2, bool stained, Col gold, float t, int reg) {
    arch(x, w + 26, top - 13, bot + 6, shade(frame, 0.55f)); arch(x, w + 14, top - 6, bot + 3, frame);                 // stone + coloured frame
    arch(x, w, top, bot, glass1);                                                                                           // glass
    // vertical gradient on the glass: lighter towards the top
    for (int i = 0; i < 10; i++) { float y0 = top + (bot - top) * i / 10.f; gfx.rect(x - w / 2 + 2, std::max(y0, top + w * 0.6f), w - 4, (bot - top) / 10.f + 1, alpha(glass2, 20 + i * 8)); }
    if (stained) {   // gold tracery + central motif
        gfx.line(x, top + 6, x, bot, alpha(gold, 220), 4); gfx.line(x - w * 0.5f + 2, top + w * 0.5f, x - w * 0.5f + 2, bot, alpha(gold, 200), 3); gfx.line(x + w * 0.5f - 2, top + w * 0.5f, x + w * 0.5f - 2, bot, alpha(gold, 200), 3);
        float cy = top + (bot - top) * 0.46f; SDL_FPoint d[4] = {{x, cy - w * 0.36f}, {x + w * 0.26f, cy}, {x, cy + w * 0.36f}, {x - w * 0.26f, cy}}; gfx.shape(d, 4, alpha(C(236, 120, 70), 235)); for (int i = 0; i < 4; i++) gfx.line(d[i].x, d[i].y, d[(i + 1) % 4].x, d[(i + 1) % 4].y, gold, 3);
        for (int i = 0; i < 6; i++) { float a = i * 1.0472f + 0.3f; gfx.ellipse(x + cosf(a) * w * 0.15f, cy + sinf(a) * w * 0.15f, w * 0.06f, w * 0.06f, alpha(C(255, 240, 220), 220)); }
        for (int k = 0; k < 2; k++) for (int j = 0; j < 2; j++) { float fx = x + (k ? 1 : -1) * w * 0.27f, fy = bot - 70 - j * 110; SDL_FPoint f[4] = {{fx, fy - 26}, {fx + 14, fy}, {fx, fy + 26}, {fx - 14, fy}}; gfx.shape(f, 4, alpha(C(240, 200, 120), 150)); gfx.ellipse(fx, fy, 5, 5, alpha(C(250, 240, 220), 200)); }
        for (int i = 0; i < 4; i++) gfx.line(x - w / 2 + 2, bot - 28 - i * 70, x + w / 2 - 2, bot - 28 - i * 70, alpha(gold, 120), 2); }
    else {   // outside view: soft foliage / sky
        for (int i = 0; i < 7; i++) { float fx = x - w / 2 + (i % 4) * w * 0.3f, fy = top + w * 0.7f + i * 38; glow(fx + 10, fy, 46, glass2, 90); }
        gfx.line(x, top + 6, x, bot, alpha(frame, 230), 3); gfx.line(x - w / 2, top + w * 0.5f + 70, x + w / 2, top + w * 0.5f + 70, alpha(frame, 230), 3); }
    gfx.rect(x - w / 2 - 12, bot, w + 24, 8, shade(frame, 0.7f)); (void)t; (void)reg; }
static void column(float x, float w, float top, float bot, Col c) {
    gfx.gradH(x - w / 2, top, w, bot - top, shade(c, 1.15f), shade(c, 0.55f)); gfx.rect(x - w / 2 + w * 0.12f, top, 3, bot - top, alpha(C(255, 255, 255), 28)); gfx.rect(x - w / 2 - 6, top, w + 12, 14, shade(c, 0.8f)); gfx.rect(x - w / 2 - 6, bot - 12, w + 12, 12, shade(c, 0.7f)); }
void drawBattlefield(float t, int reg, float boost) {
    if (getenv("ED_NOBG")) return;
    reg = clampv(reg, 0, 9); const RegionDef& R = DB.regions[reg]; Col sky = fromArr(R.sky), gr = fromArr(R.ground), ac = fromArr(R.accent); CamSave cs = saveCam(); if (!cs.on) { gfx.camOn = true; gfx.camX = SCR_W / 2.f; gfx.camY = SCR_H / 2.f; gfx.camCX = SCR_W / 2.f; gfx.camCY = SCR_H / 2.f; gfx.zoom = 1; cs = saveCam(); }
    const float L = -300, W = SCR_W + 600, HZ = 430; float lite = 0.9f + boost * 0.25f;
    // palette: bright hall tinted by the region (accent = gold / glow, sky = glass + wall tint)
    static const float mixR[10] = {0.32f, 0.3f, 0.45f, 0.5f, 0.35f, 0.4f, 0.45f, 0.5f, 0.7f, 0.65f}; float m = mixR[reg];
    Col wallT = lerpC(C(206, 232, 226), shade(sky, 1.9f), m), wallB = lerpC(C(150, 190, 190), shade(sky, 1.1f), m), stone = lerpC(C(176, 205, 205), shade(sky, 1.5f), m), frameC = lerpC(C(40, 120, 125), shade(sky, 1.2f), m * 0.8f), gold = lerpC(C(236, 196, 100), ac, 0.3f);
    Col glassOut1 = lerpC(C(170, 225, 180), shade(sky, 1.6f), m * 0.8f), glassOut2 = lerpC(C(255, 255, 225), ac, 0.3f);
    // ---- cached static layers (rendered once per region into textures) ----
    auto bake = [&](int k, int h, float y0, const std::function<void()>& fn) {
        if (!g_cache[reg][k]) { g_cache[reg][k] = mkTex(CW, h); if (!g_cache[reg][k]) { return; } SDL_Texture* old = SDL_GetRenderTarget(gfx.ren); SDL_SetRenderTarget(gfx.ren, g_cache[reg][k]); SDL_SetRenderDrawColor(gfx.ren, 0, 0, 0, 0); SDL_RenderClear(gfx.ren);
            bool son = gfx.camOn; float sx = gfx.camX, sy = gfx.camY, scx = gfx.camCX, scy = gfx.camCY, sz = gfx.zoom; gfx.camOn = true; gfx.camX = C_X0; gfx.camY = y0; gfx.camCX = 0; gfx.camCY = 0; gfx.zoom = 1; fn();
            gfx.camOn = son; gfx.camX = sx; gfx.camY = sy; gfx.camCX = scx; gfx.camCY = scy; gfx.zoom = sz; SDL_SetRenderTarget(gfx.ren, old); } };
    auto show = [&](int k, int h, float y0, float depth) { if (!g_cache[reg][k]) return; layerCam(cs, depth); float z = gfx.zoom; float dx = (C_X0 - gfx.camX) * z + gfx.camCX, dy = (y0 - gfx.camY) * z + gfx.camCY, dw = CW * z, dh = h * z;
        float x0 = std::max(dx, 0.f), y1 = std::max(dy, 0.f), x1 = std::min(dx + dw, (float)SCR_W), y2 = std::min(dy + dh, (float)SCR_H); if (x1 <= x0 || y2 <= y1) return;   // draw only the visible part
        SDL_Rect src{(int)((x0 - dx) / z), (int)((y1 - dy) / z), std::max(1, (int)((x1 - x0) / z)), std::max(1, (int)((y2 - y1) / z))}; SDL_FRect dst{x0, y1, x1 - x0, y2 - y1}; SDL_RenderCopyF(gfx.ren, g_cache[reg][k], &src, &dst); };
    bake(0, CH_WALL, C_Y_WALL, [&]() {
    gfx.grad(L, -260, W, HZ + 280, shade(wallT, 1.f), shade(wallB, 1.f)); for (int i = 0; i < 6; i++) gfx.rect(L, 40 + i * 70, W, 2, alpha(shade(wallB, 0.6f), 40));   // faint masonry courses
    // side bays with outdoor views
    window(205, 120, 70, 400, frameC, glassOut1, glassOut2, false, gold, t, reg); window(1075, 120, 70, 400, frameC, glassOut1, glassOut2, false, gold, t, reg);
    window(80, 90, 120, 400, frameC, glassOut1, glassOut2, false, gold, t, reg); window(1200, 90, 120, 400, frameC, glassOut1, glassOut2, false, gold, t, reg);
    // columns and the great stained-glass door
    column(330, 38, 40, HZ, stone); column(950, 38, 40, HZ, stone); column(-20, 44, 0, HZ, stone); column(1300, 44, 0, HZ, stone);
    window(640, 250, 12, 410, lerpC(frameC, gold, 0.25f), lerpC(glassOut1, C(70, 170, 160), 0.45f), glassOut2, true, gold, t, reg);
    for (int i = 0; i < 4; i++) gfx.rect(500 - i * 12, 408 + i * 10, 280 + i * 24, 12, shade(stone, 1.1f - i * 0.12f));                    // steps
    // light shafts from the glass onto the hall
    for (int i = 0; i < 3; i++) { float x0 = 520 + i * 120 + 0; SDL_FPoint q[4] = {{x0, 60}, {x0 + 70, 60}, {x0 + 300 + i * 40, 560}, {x0 + 120 + i * 40, 560}}; gfx.shape(q, 4, alpha(lerpC(gold, C(255, 255, 255), 0.5f), 16 + 8)); }
    });
    show(0, CH_WALL, C_Y_WALL, 0.4f);
    bake(1, CH_FLOOR, C_Y_FLOOR, [&]() {
    Col fl1 = lerpC(C(232, 240, 218), shade(gr, 1.6f), m * 0.8f), fl2 = lerpC(C(170, 200, 180), shade(gr, 1.0f), m * 0.8f); gfx.grad(L, HZ - 6, W, 700 - HZ + 266, shade(fl1, 1.f), shade(fl2, 1.f));
    for (int i = 0; i < 18; i++) { float y = HZ + 6 + i * i * 1.1f; gfx.rect(L, y, W, 1.4f + i * 0.1f, alpha(shade(fl2, 0.7f), 34)); }                   // tile rows
    for (int i = -14; i <= 14; i++) gfx.line(640 + i * 52, HZ, 640 + i * 190, 760, alpha(shade(fl2, 0.7f), 30), 1.5f);                                      // tile columns (perspective)
    gfx.ellipse(SCR_W / 2.f, 585, 640, 112, alpha(shade(fl2, 0.5f), 70)); gfx.ellipse(SCR_W / 2.f, 576, 600, 100, alpha(lerpC(fl1, gold, 0.18f), 120));      // dais
    for (int k = 0; k < 3; k++) { float rr = 1 - k * 0.22f; gfx.ring(SCR_W / 2.f, 576, 560 * rr, 2.5f, alpha(gold, 70 - k * 12)); }
    for (int i = 0; i < 8; i++) { float a = i * 0.7854f + 0.2f; float x1 = 640 + cosf(a) * 560, y1 = 576 + sinf(a) * 100, x2 = 640 + cosf(a + 0.35f) * 330, y2 = 576 + sinf(a + 0.35f) * 58; gfx.line(x1, y1, x2, y2, alpha(gold, 60), 3); gfx.ellipse(x2, y2, 5, 3, alpha(gold, 90)); }   // inlaid vines
    for (int i = 0; i < 3; i++) { float x0 = 440 + i * 130 + 0; SDL_FPoint q[4] = {{x0, 470}, {x0 + 90, 470}, {x0 + 190, 690}, {x0 + 30, 690}}; gfx.shape(q, 4, alpha(C(255, 245, 205), 34 + 10)); }   // sun patches
    glow(640, 520, 300, lerpC(gold, C(255, 255, 255), 0.4f), 70 + 20);
    });
    show(1, CH_FLOOR, C_Y_FLOOR, 0.95f);
    // ambient particles in front (region-specific)
    layerCam(cs, 1.15f);
    for (int i = 0; i < 34; i++) { float sp = 10 + H1(i, 30) * 40, x = fmodf(H1(i, 31) * W + t * sp * (reg == 4 ? 0.2f : 1.f) * (reg == 1 ? 0.5f : 1.f), W) + L, y; static const int PK[10] = {5, 1, 0, 2, 0, 4, 3, 5, 6, 6}; float s0 = 2 + 3 * H1(i, 32); int a = (int)(110 + 60 * boost);
        switch (PK[reg]) {
        case 0: y = fmodf(H1(i, 33) * 760 + t * 12, 760) - 20; gfx.circle(x, y, s0 * 0.6f, alpha(C(200, 190, 210), 70)); break;                       // drifting ash/dust
        case 1: y = 200 + H1(i, 33) * 380 + sinf(t * 0.9f + i) * 20; gfx.circle(x, y, s0 * 0.8f, alpha(C(220, 255, 140), (int)(60 + 90 * (0.5f + 0.5f * sinf(t * 2 + i))))); break;   // fireflies
        case 2: y = 760 - fmodf(H1(i, 33) * 760 + t * (30 + sp), 800); gfx.circle(x, y, s0 * 0.7f, alpha(C(255, 150, 60), a)); break;                    // rising embers
        case 3: y = 760 - fmodf(H1(i, 33) * 760 + t * 80, 800); gfx.rect(x, y, 2, 6, alpha(C(255, 200, 100), a)); break;                               // sparks
        case 4: y = 760 - fmodf(H1(i, 33) * 760 + t * (20 + sp * 0.5f), 800); gfx.ring(x, y, s0 * 1.4f, 1.5f, alpha(C(200, 240, 255), a)); break;   // bubbles
        case 5: y = fmodf(H1(i, 33) * 760 + t * 10, 760); gfx.ellipse(x, y, s0 * 4, s0 * 1.4f, alpha(C(255, 255, 255), 40)); break;                    // cloud wisps
        case 6: y = 200 + H1(i, 33) * 400 + sinf(t * 0.6f + i * 2) * 30; gfx.circle(x, y, s0 * 0.8f, alpha(C(190, 120, 255), a)); break;
        default: y = fmodf(H1(i, 33) * 760 + t * 25, 760); gfx.star(x, y, s0, alpha(i % 2 ? C(255, 150, 230) : C(170, 150, 255), a), 4); } }
    gfx.cameraOff(); gfx.grad(0, 0, SCR_W, 140, C(0, 0, 0, 70), C(0, 0, 0, 0)); gfx.grad(0, SCR_H - 150, SCR_W, 150, C(0, 0, 0, 0), C(0, 0, 0, 90));
    if (boost > 0.02f) { gfx.cameraOff(); gfx.rect(0, 0, SCR_W, SCR_H, C(255, 240, 200, (int)(boost * 40))); }
    restoreCam(cs);
}
