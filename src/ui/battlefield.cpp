#include "battlefield.h"
#include "../data/defs.h"
static float H1(int i, int s = 0) { uint32_t x = (uint32_t)(i * 7919 + s * 104729 + 13) * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (x & 0xFFFF) / 65535.f; }
struct CamSave { float cx, cy, z; bool on; };
static CamSave saveCam() { return {gfx.camX, gfx.camY, gfx.zoom, gfx.camOn}; }
static void layerCam(const CamSave& c, float depth) {   // depth 0 = infinitely far, 1 = ground plane
    float z = 1 + (c.z - 1) * depth, cx = SCR_W / 2.f + (c.cx - SCR_W / 2.f) * depth, cy = SCR_H / 2.f + (c.cy - SCR_H / 2.f) * depth; gfx.camX = cx; gfx.camY = cy; gfx.zoom = z; }
static void restoreCam(const CamSave& c) { gfx.camX = c.cx; gfx.camY = c.cy; gfx.zoom = c.z; gfx.camOn = c.on; }
void drawBattlefield(float t, int reg, float boost) {
    reg = clampv(reg, 0, 7); const RegionDef& R = DB.regions[reg]; Col sky = fromArr(R.sky), gr = fromArr(R.ground), ac = fromArr(R.accent); CamSave cs = saveCam(); if (!cs.on) { gfx.camOn = true; gfx.camX = SCR_W / 2.f; gfx.camY = SCR_H / 2.f; gfx.camCX = SCR_W / 2.f; gfx.camCY = SCR_H / 2.f; gfx.zoom = 1; cs = saveCam(); }
    const float L = -300, W = SCR_W + 600, HZ = 440;
    // 0: sky
    layerCam(cs, 0.05f); Col top = shade(sky, 0.55f + boost * 0.2f), mid = lerpC(shade(sky, 1.0f), shade(ac, 0.5f), 0.35f); gfx.grad(L, -250, W, HZ + 250, top, mid);
    // celestial body / signature feature
    switch (reg) {
    case 0: gfx.circle(930, 120, 62, alpha(C(240, 235, 255), 40)); gfx.circle(930, 120, 44, C(235, 230, 250)); gfx.circle(944, 112, 40, shade(top, 1.1f)); break;
    case 1: for (int i = 0; i < 5; i++) gfx.tri(300 + i * 160 - 40, 0, 300 + i * 160 + 40 + sinf(t * 0.4f + i) * 10, 0, 300 + i * 160 + 160, 420, alpha(C(220, 255, 200), 18)); break;   // light shafts
    case 2: gfx.circle(640, 300, 170, alpha(C(255, 120, 60), 70)); gfx.circle(640, 300, 120, C(255, 150, 70)); gfx.circle(640, 300, 100, C(255, 190, 110)); break;
    case 3: for (int i = 0; i < 4; i++) gfx.rect(200 + i * 260, 0, 36, 300, shade(sky, 0.7f)), gfx.rect(212 + i * 260, 0, 12, 300, alpha(ac, 40)); break;
    case 4: for (int i = 0; i < 6; i++) { float w = fmodf(t * 20 + i * 90, 700); gfx.rect(L, 40 + i * 62 + sinf(t + i) * 6, W, 3, alpha(C(150, 230, 255), 20)); (void)w; } break;
    case 5: gfx.circle(640, 180, 90, alpha(C(255, 245, 200), 70)); gfx.circle(640, 180, 56, C(255, 250, 225)); for (int i = 0; i < 12; i++) gfx.line(640, 180, 640 + cosf(i * 0.52f + t * 0.05f) * 800, 180 + sinf(i * 0.52f + t * 0.05f) * 800, alpha(C(255, 245, 200), 14), 18); break;
    case 6: gfx.ellipse(640, 200, 280 + sinf(t) * 10, 90, alpha(C(120, 40, 200), 50)); gfx.ellipse(640, 200, 160, 50, C(10, 0, 20)); gfx.ring(640, 200, 164, 5, alpha(C(200, 120, 255), 190)); break;
    default: for (int i = 0; i < 3; i++) gfx.ring(640, 210, 60 + i * 45 + sinf(t * 0.7f + i) * 6, 3, alpha(i % 2 ? C(255, 130, 220) : C(160, 120, 255), 130)); gfx.circle(640, 210, 36, C(255, 240, 255)); break; }
    for (int i = 0; i < 40; i++) { float x = L + H1(i) * W, y = H1(i, 1) * 330; float tw = 0.5f + 0.5f * sinf(t * (1 + H1(i, 2) * 2) + i); gfx.circle(x, y, 1 + 1.5f * H1(i, 3), alpha(C(255, 255, 255), (int)(40 + 120 * tw))); }
    // 1: far silhouettes
    layerCam(cs, 0.25f); Col far = lerpC(shade(sky, 0.5f), mid, 0.3f);
    for (int i = 0; i < 9; i++) { float x = L + i * 190 + H1(i, 5) * 60, h = 90 + H1(i, 6) * 130; switch (reg) {
        case 1: gfx.tri(x, HZ, x + 60, HZ - h * 1.4f, x + 120, HZ, far); break;
        case 3: gfx.rect(x, HZ - h, 90, h, far); gfx.rect(x + 20, HZ - h - 30, 16, 30, far); break;
        case 4: gfx.ellipse(x + 60, HZ + 10, 120, h * 0.7f, far); break;
        case 5: gfx.rect(x + 30, HZ - h * 1.6f, 36, h * 1.6f, far); gfx.tri(x + 24, HZ - h * 1.6f, x + 72, HZ - h * 1.6f, x + 48, HZ - h * 1.6f - 40, far); break;
        default: gfx.tri(x, HZ, x + 110, HZ - h, x + 220, HZ, far); } }
    // 2: mid features
    layerCam(cs, 0.55f); Col mdc = lerpC(shade(sky, 0.38f), shade(gr, 0.4f), 0.5f);
    for (int i = 0; i < 8; i++) { float x = L + i * 215 + H1(i, 9) * 50, h = 110 + H1(i, 10) * 110; switch (reg) {
        case 0: gfx.rect(x, HZ - h, 34, h, mdc); gfx.rect(x - 8, HZ - h - 14, 50, 16, mdc); if (i % 2) gfx.tri(x + 34, HZ - h, x + 120, HZ, x + 34, HZ, mdc); break;           // broken pillars + rubble
        case 1: gfx.rect(x + 20, HZ - h, 22, h, mdc); gfx.circle(x + 31, HZ - h, 62, mdc); gfx.circle(x - 10, HZ - h + 30, 44, mdc); gfx.circle(x + 70, HZ - h + 26, 46, mdc); break;  // trees
        case 2: gfx.tri(x, HZ, x + 60, HZ - h * 1.2f, x + 120, HZ, mdc); gfx.tri(x + 60, HZ - h * 1.2f, x + 74, HZ - h * 0.4f, x + 46, HZ - h * 0.5f, alpha(C(255, 120, 60), 90)); break;   // cracked cinder spires
        case 3: gfx.rect(x, HZ - h, 70, h, mdc); gfx.rect(x + 10, HZ - h - 44, 12, 44, mdc); gfx.circle(x + 16, HZ - h - 52, 10 + 5 * sinf(t * 2 + i), alpha(C(180, 190, 200), 60)); gfx.rect(x + 14, HZ - h + 20, 42, 6, alpha(C(255, 170, 60), 140)); break;   // foundry stacks + vents
        case 4: for (int j = 0; j < 4; j++) gfx.rect(x + j * 20, HZ - h * (0.5f + 0.15f * j), 14, h * (0.5f + 0.15f * j), mdc); gfx.tri(x, HZ - h, x + 40, HZ - h - 40, x + 80, HZ - h, mdc); break;   // drowned colonnade
        case 5: gfx.rect(x, HZ - h, 40, h, mdc); gfx.tri(x - 8, HZ - h, x + 48, HZ - h, x + 20, HZ - h - 50, alpha(C(255, 255, 255), 90)); gfx.rect(x + 14, HZ - h + 14, 12, 26, alpha(C(255, 235, 170), 150)); break;
        case 6: for (int j = 0; j < 3; j++) gfx.tri(x + j * 30, HZ, x + j * 30 + 28, HZ - h * (0.6f + 0.2f * j), x + j * 30 + 56, HZ, mdc); gfx.circle(x + 60, HZ - h * 0.5f, 7, alpha(C(220, 130, 255), 120 + (int)(80 * sinf(t * 3 + i)))); break;
        default: gfx.tri(x, HZ, x + 36, HZ - h * 1.3f, x + 72, HZ, mdc); gfx.line(x + 36, HZ - h * 1.3f, x + 36, HZ - h * 2.6f, alpha(C(255, 130, 220), 120), 3); } }
    // ground plane
    layerCam(cs, 0.95f); gfx.grad(L, HZ - 4, W, 700 - HZ + 260, lerpC(shade(gr, 0.75f), shade(ac, 0.5f), 0.12f), shade(gr, 0.3f));
    for (int i = 0; i < 16; i++) { float y = HZ + 10 + i * i * 1.15f; gfx.rect(L, y, W, 1.5f + i * 0.12f, alpha(shade(gr, 1.3f), 18 + i)); }   // perspective bands
    for (int i = 0; i < 24; i++) { float x = L + H1(i, 20) * W, y = HZ + 30 + H1(i, 21) * 260; gfx.ellipse(x, y, 10 + H1(i, 22) * 24, 2 + H1(i, 22) * 5, alpha(shade(gr, 0.5f), 90)); }
    // fighting arena disc
    gfx.ellipse(SCR_W / 2.f, 566, 610, 112, C(0, 0, 0, 70)); gfx.ellipse(SCR_W / 2.f, 560, 590, 100, alpha(shade(ac, 0.22f), 120)); gfx.ellipse(SCR_W / 2.f, 560, 470, 70, alpha(shade(ac, 0.3f), 60));
    // ambient particles in front (region-specific)
    layerCam(cs, 1.15f);
    for (int i = 0; i < 34; i++) { float sp = 10 + H1(i, 30) * 40, x = fmodf(H1(i, 31) * W + t * sp * (reg == 4 ? 0.2f : 1.f) * (reg == 1 ? 0.5f : 1.f), W) + L, y; float s0 = 2 + 3 * H1(i, 32); int a = (int)(110 + 60 * boost);
        switch (reg) {
        case 0: y = fmodf(H1(i, 33) * 760 + t * 12, 760) - 20; gfx.circle(x, y, s0 * 0.6f, alpha(C(200, 190, 210), 70)); break;                       // drifting ash/dust
        case 1: y = 200 + H1(i, 33) * 380 + sinf(t * 0.9f + i) * 20; gfx.circle(x, y, s0 * 0.8f, alpha(C(220, 255, 140), (int)(60 + 90 * (0.5f + 0.5f * sinf(t * 2 + i))))); break;   // fireflies
        case 2: y = 760 - fmodf(H1(i, 33) * 760 + t * (30 + sp), 800); gfx.circle(x, y, s0 * 0.7f, alpha(C(255, 150, 60), a)); break;                    // rising embers
        case 3: y = 760 - fmodf(H1(i, 33) * 760 + t * 80, 800); gfx.rect(x, y, 2, 6, alpha(C(255, 200, 100), a)); break;                               // sparks
        case 4: y = 760 - fmodf(H1(i, 33) * 760 + t * (20 + sp * 0.5f), 800); gfx.ring(x, y, s0 * 1.4f, 1.5f, alpha(C(200, 240, 255), a)); break;   // bubbles
        case 5: y = fmodf(H1(i, 33) * 760 + t * 10, 760); gfx.ellipse(x, y, s0 * 4, s0 * 1.4f, alpha(C(255, 255, 255), 40)); break;                    // cloud wisps
        case 6: y = 200 + H1(i, 33) * 400 + sinf(t * 0.6f + i * 2) * 30; gfx.circle(x, y, s0 * 0.8f, alpha(C(190, 120, 255), a)); break;
        default: y = fmodf(H1(i, 33) * 760 + t * 25, 760); gfx.star(x, y, s0, alpha(i % 2 ? C(255, 150, 230) : C(170, 150, 255), a), 4); } }
    restoreCam(cs);
}
