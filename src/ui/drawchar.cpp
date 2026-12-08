#include "drawchar.h"
namespace {
struct Ctx { float x, y, s, dir; float tint, alpha; };
Col K(const Ctx& c, Col col) { if (c.tint > 0) col = lerpC(col, C(255, 255, 255, col.a), c.tint); col.a = (Uint8)(col.a * c.alpha); return col; }
}
static Col rgb(const uint8_t* p) { return C(p[0], p[1], p[2]); }
static void P(const Ctx& c, float ox, float oy, float& X, float& Y) { X = c.x + ox * c.dir * c.s; Y = c.y + oy * c.s; }
static void R(const Ctx& c, float ox, float oy, float w, float h, Col col) { float X, Y; P(c, ox, oy, X, Y); float W = w * c.s, H = h * c.s; gfx.rrect(c.dir > 0 ? X : X - W, Y, W, H, std::min(W, H) * 0.3f, K(c, col)); }
static void Ci(const Ctx& c, float ox, float oy, float r, Col col) { float X, Y; P(c, ox, oy, X, Y); gfx.circle(X, Y, r * c.s, K(c, col)); }
static void El(const Ctx& c, float ox, float oy, float rx, float ry, Col col) { float X, Y; P(c, ox, oy, X, Y); gfx.ellipse(X, Y, rx * c.s, ry * c.s, K(c, col)); }
static void Tr(const Ctx& c, float x1, float y1, float x2, float y2, float x3, float y3, Col col) { float a, b, d, e, f, g; P(c, x1, y1, a, b); P(c, x2, y2, d, e); P(c, x3, y3, f, g); gfx.tri(a, b, d, e, f, g, K(c, col)); }
static void Qu(const Ctx& c, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, Col col) { float p[8]; P(c, x1, y1, p[0], p[1]); P(c, x2, y2, p[2], p[3]); P(c, x3, y3, p[4], p[5]); P(c, x4, y4, p[6], p[7]); gfx.quad(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], K(c, col)); }
static void Ln(const Ctx& c, float x1, float y1, float x2, float y2, float th, Col col) { float a, b, d, e; P(c, x1, y1, a, b); P(c, x2, y2, d, e); gfx.line(a, b, d, e, K(c, col), std::max(1.f, th * c.s)); }

void drawWeaponIcon(const std::string& t, float x, float y, float s, Col c) {   // generic icon centred at x,y within s px
    Ctx k{x, y, s / 60.f, 1, 0, 1}; Col d = shade(c, 0.6f), l = lerpC(c, C(255, 255, 255), 0.5f);
    if (t == "sword" || t == "greatsword") { Ln(k, -20, 20, 20, -20, t == "sword" ? 5 : 9, l); Ln(k, -22, 12, -8, 24, 4, d); Ln(k, -26, 24, -14, 12, 5, c); }
    else if (t == "dagger") { Ln(k, -10, 14, 12, -14, 4, l); Ln(k, -14, 10, -4, 20, 4, d); }
    else if (t == "spear") { Ln(k, -22, 24, 18, -16, 3, d); Tr(k, 14, -22, 26, -26, 22, -10, l); }
    else if (t == "bow") { Ln(k, 0, -24, -14, 0, 3, c); Ln(k, -14, 0, 0, 24, 3, c); Ln(k, 0, -24, 0, 24, 1, l); }
    else if (t == "crossbow") { Ln(k, -22, 0, 22, 0, 4, c); Ln(k, -16, -14, 0, 10, 3, d); Ln(k, 16, -14, 0, 10, 3, d); }
    else if (t == "staff") { Ln(k, -18, 24, 14, -14, 4, d); Ci(k, 18, -18, 8, l); }
    else if (t == "wand") { Ln(k, -14, 16, 10, -8, 4, d); k.s *= 1; gfx.star(x + 14 * k.s, y - 12 * k.s, 8 * k.s, l, 5); }
    else if (t == "hammer") { Ln(k, -16, 22, 10, -8, 4, d); R(k, 0, -26, 28, 16, c); }
    else if (t == "axe") { Ln(k, -16, 22, 12, -16, 4, d); Tr(k, 4, -22, 26, -12, 8, 0, l); }
    else if (t == "shield") { R(k, -18, -22, 36, 40, c); Tr(k, -18, 16, 18, 16, 0, 28, c); Ci(k, 0, -4, 8, l); }
    else if (t == "relic") { R(k, -16, -18, 32, 38, d); R(k, -12, -14, 24, 30, c); Ci(k, 0, 0, 7, l); }
    else if (t == "firearm") { R(k, -22, -8, 40, 10, d); R(k, -22, -8, 22, 10, c); R(k, -14, 0, 8, 18, d); }
    else { Ci(k, 0, 0, 14, c); }
}
void drawItemIcon(int slot, const std::string& type, float x, float y, float s, Col c) {
    Ctx k{x, y, s / 60.f, 1, 0, 1}; Col d = shade(c, 0.6f), l = lerpC(c, C(255, 255, 255), 0.5f);
    switch (slot) {
    case SL_MAIN: case SL_OFF: drawWeaponIcon(type, x, y, s, c); break;
    case SL_HELM: El(k, 0, 0, 22, 20, c); R(k, -22, 2, 44, 14, d); R(k, -3, -20, 6, 22, l); break;
    case SL_CHEST: Qu(k, -22, -22, 22, -22, 16, 24, -16, 24, c); R(k, -6, -22, 12, 46, l); Ci(k, 0, -4, 6, d); break;
    case SL_GLOVES: R(k, -14, -8, 28, 28, c); R(k, -16, -22, 6, 18, d); R(k, -6, -24, 6, 20, d); R(k, 4, -22, 6, 18, d); break;
    case SL_BOOTS: R(k, -10, -22, 18, 34, c); R(k, -14, 8, 34, 14, d); break;
    case SL_ACC: gfx.ring(x, y + 4 * k.s, 14 * k.s, 5 * k.s, c); Ci(k, 0, -12, 7, l); break;
    default: Ci(k, 0, 0, 20, d); Ci(k, 0, 0, 14, c); gfx.star(x, y, 9 * k.s, l, 4); break;
    }
}
void drawElemIcon(int e, float x, float y, float r) {
    Col cs[6] = {C(255, 120, 50), C(70, 160, 255), C(90, 200, 90), C(255, 230, 70), C(255, 250, 200), C(160, 80, 220)}; Col c = cs[clampv(e, 0, 5)];
    gfx.circle(x, y, r, C(20, 20, 30, 220)); gfx.ring(x, y, r - 1, 2, c);
    Ctx k{x, y, r / 14.f, 1, 0, 1};
    switch (e) { case 0: Tr(k, 0, -9, 6, 4, -6, 4, c); Tr(k, 0, -3, 3, 6, -3, 6, C(255, 220, 120)); break;
        case 1: Tr(k, 0, -9, 6, 2, -6, 2, c); Ci(k, 0, 3, 6, c); break; case 2: Ci(k, -3, 0, 5, c); Ci(k, 3, 0, 5, c); Ln(k, 0, 8, 0, -2, 2, shade(c, 0.7f)); break;
        case 3: Tr(k, 2, -9, -5, 1, 1, 1, c); Tr(k, -1, 0, 5, 0, -2, 9, c); break; case 4: gfx.star(x, y, r * 0.65f, c, 8); break; default: Ci(k, 0, 0, 7, c); Ci(k, 3, -2, 6, C(20, 20, 30)); break; }
}
void drawClassIcon(int cl, float x, float y, float r, Col c) {
    gfx.circle(x, y, r, C(20, 20, 35, 230)); gfx.ring(x, y, r - 1, 2, c); Ctx k{x, y, r / 14.f, 1, 0, 1};
    switch (cl) { case 0: Ln(k, -6, 6, 6, -6, 3, c); Ln(k, -7, 2, -2, 7, 2, c); break; case 1: R(k, -6, -7, 12, 12, c); Tr(k, -6, 4, 6, 4, 0, 10, c); break;
        case 2: Tr(k, -7, 6, 0, -8, 7, 6, c); Tr(k, -3, 6, 0, -2, 3, 6, C(20, 20, 35)); break; case 3: Ln(k, -6, 0, 6, 0, 2, c); Tr(k, 6, 0, 1, -4, 1, 4, c); break;
        case 4: gfx.star(x, y, r * 0.65f, c, 4); break; case 5: R(k, -2, -7, 4, 14, c); R(k, -7, -2, 14, 4, c); break; case 6: Ci(k, 0, 0, 3, c); Ci(k, -6, 3, 2, c); Ci(k, 6, 3, 2, c); Ci(k, 0, -6, 2, c); break;
        default: gfx.ring(x, y, r * 0.5f, 2, c); Ci(k, 0, 0, 2, c); break; }
}
static void weaponOn(const Ctx& c, const std::string& t, float hx, float hy, float ang, Col col) {   // weapon held at hand (hx,hy), angle in degrees (0=up)
    float a = ang * 3.14159f / 180; float dx = sinf(a), dy = -cosf(a); Col steel = C(210, 220, 235), dk = C(90, 70, 50);
    auto along = [&](float d0, float d1, float th, Col cc) { Ln(c, hx + dx * d0, hy + dy * d0, hx + dx * d1, hy + dy * d1, th, cc); };
    if (t == "sword") { along(-6, 4, 3, dk); along(2, 36, 4, steel); along(1, 3, 12, dk); }
    else if (t == "greatsword") { along(-10, 4, 4, dk); along(3, 52, 8, steel); along(2, 4, 18, dk); }
    else if (t == "dagger") { along(-4, 3, 3, dk); along(2, 20, 3, steel); }
    else if (t == "spear") { along(-24, 40, 3, dk); float tx = hx + dx * 44, ty = hy + dy * 44; Tr(c, tx - dy * 4, ty + dx * 4, tx + dy * 4, ty - dx * 4, tx + dx * 14, ty + dy * 14, steel); }
    else if (t == "bow") { Ln(c, hx - 4, hy - 26, hx + 6, hy, 3, dk); Ln(c, hx + 6, hy, hx - 4, hy + 26, 3, dk); Ln(c, hx - 4, hy - 26, hx - 4, hy + 26, 1, C(230, 230, 220)); }
    else if (t == "crossbow") { Ln(c, hx - 2, hy, hx + 22, hy - 2, 4, dk); Ln(c, hx + 16, hy - 12, hx + 20, hy + 10, 3, steel); }
    else if (t == "staff") { along(-20, 44, 3, dk); float tx = hx + dx * 48, ty = hy + dy * 48; Ci(c, tx, ty, 6, C(160, 230, 255)); Ci(c, tx, ty, 3, C(255, 255, 255)); }
    else if (t == "wand") { along(-3, 20, 3, dk); float tx = hx + dx * 22, ty = hy + dy * 22; Ci(c, tx, ty, 4, C(255, 240, 150)); }
    else if (t == "hammer") { along(-8, 30, 3, dk); float tx = hx + dx * 32, ty = hy + dy * 32; R(c, tx - 4, ty - 10, 20, 16, C(150, 150, 165)); }
    else if (t == "axe") { along(-8, 34, 3, dk); float tx = hx + dx * 30, ty = hy + dy * 30; Tr(c, tx, ty - 10, tx + 18, ty, tx, ty + 10, steel); }
    else if (t == "shield") { R(c, hx - 6, hy - 14, 20, 28, C(180, 160, 90)); Ci(c, hx + 4, hy, 5, C(230, 60, 60)); }
    else if (t == "relic") { R(c, hx - 4, hy - 10, 16, 20, C(100, 60, 140)); Ci(c, hx + 4, hy, 4, C(255, 230, 120)); }
    else if (t == "firearm") { R(c, hx - 6, hy - 3, 26, 6, C(70, 70, 80)); R(c, hx - 6, hy, 8, 12, dk); }
}

static void hairDraw(const Ctx& c, const Look& L, Col hc, float hy, float r) {
    switch (L.hs % 5) {
    case 0: El(c, 0, hy - r * 0.3f, r * 1.05f, r * 0.85f, hc); break;                              // short cap
    case 1: R(c, -r * 1.1f, hy - r * 0.9f, r * 2.2f, r * 2.6f, hc); break;                         // long
    case 2: for (int i = -2; i <= 2; i++) Tr(c, i * r * 0.45f - r * 0.3f, hy - r * 0.6f, i * r * 0.45f + r * 0.3f, hy - r * 0.6f, i * r * 0.45f, hy - r * 1.7f, hc); El(c, 0, hy - r * 0.4f, r, r * 0.7f, hc); break;   // spiky
    case 3: El(c, 0, hy - r * 0.4f, r * 1.05f, r * 0.8f, hc); Ci(c, -r * 1.1f, hy + r * 0.5f, r * 0.5f, hc); break;   // ponytail-ish
    default: El(c, 0, hy - r * 0.55f, r * 1.0f, r * 0.55f, hc); break; }                           // thin
}
void drawHero(const HeroDef& H, float x, float footY, float scale, const Pose& p, int awaken) {
    const Look& L = H.look; Ctx c{x, footY, scale * L.size, p.flip ? -1.f : 1.f, p.tint, p.alpha}; float t = p.t;
    float bob = p.kind == 5 ? 0 : sinf(t * 2.4f + H.idx) * 2.2f, lean = 0, lift = 0;
    // attack phases: anticipation (0-.3) -> strike (.3-.5) -> follow-through/recover (.5-1)
    float aAnt = 0, aStr = 0, aRec = 0; bool stab = false, shoot = false; { const std::string& w0 = L.wpn; stab = (w0 == "spear" || w0 == "dagger"); shoot = (w0 == "bow" || w0 == "crossbow" || w0 == "firearm" || w0 == "staff" || w0 == "wand" || w0 == "relic");
        if (p.kind == 1) { float k = p.k; aAnt = k < 0.3f ? k / 0.3f : 0; aStr = k < 0.3f ? 0 : (k < 0.5f ? (k - 0.3f) / 0.2f : 1); aRec = k > 0.5f ? (k - 0.5f) / 0.5f : 0; if (k >= 0.3f && k < 0.5f) aAnt = 1; if (k >= 0.5f) aAnt = 1; } }
    if (p.kind == 1) lean = shoot ? (aStr < 1 ? -6 * aAnt + 10 * aStr : 4 * (1 - aRec)) : (-9 * aAnt + 24 * aStr) * (1 - aRec) + 0; if (p.kind == 2) lift = sinf(p.k * 3.14159f) * 14; if (p.kind == 3) lean = -6 * (1 - p.k); if (p.kind == 4) bob = -fabsf(sinf(t * 6)) * 12;
    if (p.kind == 5) { c.alpha *= 1 - p.k; c.y += p.k * 14; }
    c.x += (p.lunge) * c.dir * c.s * 0.0f; float bw = L.body == "slim" ? 17.f : (L.body == "bulky" ? 27.f : (L.body == "small" ? 19.f : 21.f)); if (L.body == "small") c.s *= 0.9f;
    Col c1 = rgb(L.c1), c2 = rgb(L.c2), c3 = rgb(L.c3), skin = rgb(L.skin), hair = rgb(L.hair), dk = shade(c1, 0.55f);
    // ground shadow + aura
    El(c, 0, 0, 30, 8, C(0, 0, 0, 90)); if (L.aura && p.aura) { float pr = 0.5f + 0.5f * sinf(t * 3); Col ac = alpha(c3, 50 + (int)(40 * pr)); Ci(c, 0, -70 + bob, 62 + pr * 6, ac); Ci(c, 0, -70 + bob, 46, alpha(c3, 40)); }
    if (awaken > 0) { for (int i = 0; i < awaken * 2; i++) { float a = t * 1.6f + i * 3.14159f / awaken; Ci(c, cosf(a) * 38, -70 + sinf(a) * 14 + bob, 3, alpha(C(255, 255, 255), 200)); } }
    float yb = bob;
    // behind-the-body extras
    const std::string& e = L.ext;
    if (e == "wings" || e == "bat_wings" || e == "fae_wings") { float fl = sinf(t * 4) * 6; Col wc = e == "wings" ? C(250, 250, 255, 235) : (e == "bat_wings" ? C(70, 30, 90) : C(190, 255, 200, 190)); for (int sd = -1; sd <= 1; sd += 2) { float f = 1; Qu(c, sd * 8 * f, -90 + yb, sd * (46 + fl) * f, -128 + yb, sd * (56 + fl) * f, -76 + yb, sd * 12 * f, -62 + yb, wc); if (e != "fae_wings") Qu(c, sd * 10 * f, -78 + yb, sd * (50 + fl) * f, -84 + yb, sd * (40 + fl) * f, -48 + yb, sd * 12 * f, -56 + yb, shade(wc, 0.85f)); } }
    if (e == "tail") { float sw = sinf(t * 3) * 6; Ln(c, -6, -44 + yb, -30 + sw, -34 + yb, 6, c2); Ln(c, -30 + sw, -34 + yb, -44 + sw, -50 + yb, 5, c2); Ci(c, -45 + sw, -52 + yb, 5, c3); }
    if (e == "tentacles") for (int i = 0; i < 4; i++) { float sw = sinf(t * 2.5f + i) * 8; Ln(c, -8 + i * 5, -50 + yb, -30 + i * 20 + sw, -16, 5, shade(c2, 0.8f)); Ci(c, -30 + i * 20 + sw, -16, 4, c3); }
    if (e == "jets") { for (int sd = -1; sd <= 1; sd += 2) { R(c, sd * 20 - 4, -90 + yb, 8, 18, C(90, 100, 110)); Tr(c, sd * 20 - 4, -72 + yb, sd * 20 + 4, -72 + yb, sd * 20, -72 + 14 + sinf(t * 25) * 4 + yb, C(255, 170, 60, 220)); } }
    if (L.cape) { float sw = sinf(t * 2 + 1) * 3; Qu(c, -bw * 0.8f, -96 + yb, bw * 0.8f, -96 + yb, bw * 1.1f + sw, -28, -bw * 1.1f + sw, -28, shade(c2, 0.7f)); }
    // legs
    float lg = p.kind == 1 ? sinf(p.k * 3.14159f) * 4 : 0; R(c, -bw * 0.5f - 5 - lg, -48, 10, 48, shade(c1, 0.7f)); R(c, bw * 0.5f - 5 + lg, -48, 10, 48, shade(c1, 0.7f)); R(c, -bw * 0.5f - 7 - lg, -8, 14, 8, dk); R(c, bw * 0.5f - 7 + lg, -8, 14, 8, dk);
    // torso
    float tx = lean * 0.5f; Qu(c, -bw + tx, -100 + yb, bw + tx, -100 + yb, bw * 0.8f, -46 + yb * 0.3f, -bw * 0.8f, -46 + yb * 0.3f, c1);
    R(c, -bw * 0.8f, -52 + yb * 0.3f, bw * 1.6f, 7, c3); Ci(c, 0, -49 + yb * 0.3f, 3.5f, c2); Qu(c, -bw + tx, -100 + yb, -bw * 0.5f + tx, -100 + yb, -2, -48, -bw * 0.8f, -48, c2);
    if (e == "shoulders") for (int sd = -1; sd <= 1; sd += 2) { Tr(c, sd * bw + tx, -100 + yb, sd * (bw + 12) + tx, -118 + yb, sd * (bw - 4) + tx, -104 + yb, C(140, 150, 165)); El(c, sd * bw + tx, -98 + yb, 9, 7, C(150, 160, 175)); }
    // far arm + weapon (right side of the screen when facing right)
    float armY = -94 + yb - lift; Ln(c, -bw + tx, -92 + yb, -bw - 6 + tx, -66 + yb, 7, shade(c1, 0.8f)); Ci(c, -bw - 6 + tx, -64 + yb, 4.5f, skin);
    float hx = bw + 6 + tx + lean, hy = -66 + yb - lift * 1.5f; float wang = 20 + (p.kind == 2 ? -20 : 0) + (p.kind == 4 ? -30 : 0);
    if (p.kind == 1) { if (stab) { wang = 50 - 40 * aAnt + 55 * aStr * (1 - aRec); hx += (-8 * aAnt + 30 * aStr) * (1 - aRec); } else if (shoot) { wang = 20 + 18 * aAnt - 30 * aStr * (1 - aRec); hx += -6 * aAnt * (1 - aStr) + 4 * aStr * (1 - aRec); hy -= 10 * aStr * (1 - aRec); }
        else { wang = 20 + 70 * aAnt - 190 * aStr; if (aRec > 0) wang = (20 + 70 - 190) + (20 - (20 + 70 - 190)) * aRec; hy -= 12 * aAnt * (1 - aStr); } }
    Ln(c, bw + tx, -92 + yb, hx, hy, 7, c1); Ci(c, hx, hy, 4.5f, skin);
    if (e == "extra_arms") { Ln(c, bw * 0.6f + tx, -80 + yb, bw + 14 + tx, -52 + yb, 5, c2); Ln(c, -bw * 0.6f + tx, -80 + yb, -bw - 14 + tx, -52 + yb, 5, c2); }
    if (e == "mech_arm") { R(c, -bw - 14 + tx, -84 + yb, 12, 30, C(120, 130, 145)); Ci(c, -bw - 8 + tx, -52 + yb, 6, C(255, 170, 60)); }
    std::string w = L.wpn; if (w == "shield" || w == "relic") w = "sword";
    weaponOn(c, w, hx, hy, wang, c3);
    if (p.kind == 1 && aStr > 0 && aRec < 0.6f && !shoot) {   // motion trail behind the strike
        float len = w == "greatsword" ? 54.f : (w == "dagger" ? 22.f : 40.f), fade = (1 - aRec / 0.6f); Col tc = lerpC(c3, C(255, 255, 255), 0.6f);
        if (stab) { for (int i = 1; i <= 4; i++) { float back = i * 9.f * aStr; Ln(c, hx - back - 4, hy - i * 1.5f, hx - back + 12, hy - i * 1.5f, 3.f - i * 0.5f, alpha(tc, (int)(150 * fade / i))); } }
        else { float a1 = wang, a0 = aStr >= 1 ? wang + 10 : 90; for (int i = 0; i < 7; i++) { float f0 = (float)i / 7, f1 = (float)(i + 1) / 7; float A0 = (a0 + (a1 - a0) * f0 - 0) * 3.14159f / 180, A1 = (a0 + (a1 - a0) * f1) * 3.14159f / 180;
            Ln(c, hx + sinf(A0) * len, hy - cosf(A0) * len, hx + sinf(A1) * len, hy - cosf(A1) * len, 3 + f1 * 7, alpha(tc, (int)(210 * f1 * fade))); } } }
    // head
    float hyc = -118 + yb + lean * 0.1f, hr = L.body == "small" ? 19.f : 17.f, hxc = lean * 0.3f;
    Ln(c, hxc, hyc + hr - 2, tx, -100 + yb, 8, skin);
    if (L.head == "tentacle") for (int i = -1; i <= 1; i++) Ln(c, hxc + i * 6, hyc - 6, hxc + i * 14 + sinf(t * 3 + i) * 5, hyc - 30, 4, c2);
    bool hooded = L.head == "hood"; if (hooded) Tr(c, hxc - hr * 1.4f, hyc + hr * 1.2f, hxc + hr * 1.4f, hyc + hr * 1.2f, hxc, hyc - hr * 1.7f, shade(c1, 0.85f));
    Ci(c, hxc, hyc, hr, skin); if (!hooded && L.head != "helm") hairDraw(c, L, hair, hyc, hr);
    float ex = hr * 0.38f; bool cyc = L.head == "eye"; if (cyc) { Ci(c, hxc + 4, hyc - 2, 6, C(255, 255, 255)); Ci(c, hxc + 5, hyc - 2, 3, C(200, 30, 60)); } else { Ci(c, hxc - ex + 4, hyc, 2.4f, C(30, 25, 40)); Ci(c, hxc + ex + 4, hyc, 2.4f, C(30, 25, 40)); }
    if (L.head == "helm") { El(c, hxc, hyc - 3, hr * 1.1f, hr * 1.0f, C(160, 170, 185)); R(c, hxc - hr, hyc - 2, hr * 2, 5, C(40, 40, 55)); Tr(c, hxc - 4, hyc - hr, hxc + 4, hyc - hr, hxc, hyc - hr - 12, c2); }
    if (L.head == "visor") { El(c, hxc, hyc - 3, hr * 1.1f, hr, C(130, 140, 155)); R(c, hxc - hr * 0.9f, hyc - 6, hr * 1.8f, 7, C(90, 230, 255, 230)); }
    if (L.head == "mask") R(c, hxc - hr * 0.9f, hyc, hr * 1.8f, hr * 0.9f, C(230, 230, 235)); if (L.head == "horns") { Tr(c, hxc - hr * 0.8f, hyc - hr * 0.6f, hxc - hr * 0.4f, hyc - hr * 0.9f, hxc - hr * 1.5f, hyc - hr * 2.2f, C(230, 220, 200)); Tr(c, hxc + hr * 0.8f, hyc - hr * 0.6f, hxc + hr * 0.4f, hyc - hr * 0.9f, hxc + hr * 1.5f, hyc - hr * 2.2f, C(230, 220, 200)); }
    if (L.head == "crown") { for (int i = -2; i <= 2; i++) Tr(c, hxc + i * 6 - 3, hyc - hr + 2, hxc + i * 6 + 3, hyc - hr + 2, hxc + i * 6, hyc - hr - 9, C(255, 215, 80)); R(c, hxc - 14, hyc - hr + 2, 28, 5, C(240, 190, 60)); }
    if (L.head == "halo") gfx.ring(c.x + (hxc + 3) * c.dir * c.s, c.y + (hyc - hr - 9) * c.s, 13 * c.s, 3 * c.s, K(c, C(255, 240, 140, 230)));
    if (L.head == "antlers") for (int sd = -1; sd <= 1; sd += 2) { Ln(c, hxc + sd * 6, hyc - hr, hxc + sd * 14, hyc - hr - 22, 3, C(150, 110, 70)); Ln(c, hxc + sd * 11, hyc - hr - 12, hxc + sd * 22, hyc - hr - 16, 3, C(150, 110, 70)); Ln(c, hxc + sd * 14, hyc - hr - 22, hxc + sd * 12, hyc - hr - 32, 3, C(150, 110, 70)); }
    if (L.head == "ears") for (int sd = -1; sd <= 1; sd += 2) Tr(c, hxc + sd * hr * 0.9f, hyc - 4, hxc + sd * hr * 0.9f, hyc + 4, hxc + sd * (hr + 14), hyc - 8, skin);
    if (L.head == "antenna") { Ln(c, hxc + 6, hyc - hr, hxc + 10, hyc - hr - 16, 2, C(150, 160, 170)); Ci(c, hxc + 10, hyc - hr - 17, 3, C(255, 80, 80)); }
    if (L.head == "flower") { Ci(c, hxc + 10, hyc - hr + 2, 5, C(255, 120, 170)); Ci(c, hxc + 10, hyc - hr + 2, 2.4f, C(255, 230, 120)); }
    if (e == "leaves") for (int i = 0; i < 4; i++) { float a = t * 1.2f + i * 1.57f; El(c, cosf(a) * 36, -80 + sinf(a) * 16 + yb, 5, 3, C(100, 200, 90, 220)); }
    if (e == "orbs") for (int i = 0; i < 3; i++) { float a = t * 1.8f + i * 2.09f; Ci(c, cosf(a) * 34, -76 + sinf(a) * 10 + yb, 5, alpha(c3, 230)); Ci(c, cosf(a) * 34, -76 + sinf(a) * 10 + yb, 2.5f, C(255, 255, 255, 220)); }
    if (L.wpn == "shield") weaponOn(c, "shield", -bw - 8 + tx, -66 + yb, 0, c3); if (L.wpn == "relic") weaponOn(c, "relic", -bw - 8 + tx, -66 + yb, 0, c3);
    if (p.kind == 2) { float a = sinf(p.k * 3.14159f); gfx.ring(c.x + (hx)*c.dir * c.s, c.y + (hy - 10) * c.s, (10 + 22 * p.k) * c.s, 3, K(c, alpha(c3, (int)(200 * a)))); }
}
void drawPortrait(const HeroDef& H, float x, float y, float w, float h, bool dark, float t) {
    gfx.clip(x, y, w, h); Pose p; p.t = t; p.aura = false; if (dark) p.tint = 0; float s = w / 120.f; float s2 = h / 150.f; s = std::min(s, s2 * 1.0f) * 1.55f;
    drawHero(H, x + w * 0.5f, y + h * 0.5f + 120 * s * 0.62f, s, p);
    if (dark) gfx.rect(x, y, w, h, C(0, 0, 0, 190)); gfx.unclip();
}

void drawSummon(const std::string& k, float x, float fy, float s, const Pose& p, Col tint) {
    Ctx c{x, fy, s, p.flip ? -1.f : 1.f, p.tint, p.alpha}; float t = p.t, b = sinf(t * 4) * 2; El(c, 0, 0, 16, 5, C(0, 0, 0, 80));
    if (k == "skeleton") { R(c, -6, -34 + b, 12, 20, C(225, 225, 210)); Ci(c, 0, -42 + b, 8, C(235, 235, 220)); Ci(c, -3, -43 + b, 2, C(20, 20, 20)); Ci(c, 3, -43 + b, 2, C(20, 20, 20)); R(c, -5, -14, 4, 14, C(210, 210, 195)); R(c, 1, -14, 4, 14, C(210, 210, 195)); Ln(c, 6, -30 + b, 16, -38 + b, 2, C(190, 190, 200)); }
    else if (k == "golem") { R(c, -14, -44 + b, 28, 30, C(120, 125, 140)); R(c, -9, -56 + b, 18, 14, C(135, 140, 155)); R(c, -6, -52 + b, 12, 3, C(255, 200, 80)); R(c, -12, -14, 10, 14, C(95, 100, 115)); R(c, 2, -14, 10, 14, C(95, 100, 115)); R(c, -22, -42 + b, 8, 22, C(110, 115, 130)); R(c, 14, -42 + b, 8, 22, C(110, 115, 130)); }
    else if (k == "totem") { R(c, -8, -50, 16, 50, C(150, 110, 70)); Ci(c, 0, -52 + b, 10, C(180, 140, 90)); Ci(c, 0, -52 + b, 4, alpha(tint, 255)); gfx.ring(c.x, c.y - 52 * c.s, (14 + sinf(t * 4) * 3) * c.s, 2, K(c, alpha(tint, 150))); }
    else if (k == "spirit") { El(c, 0, -26 + b * 2, 11, 14, C(190, 230, 255, 190)); Tr(c, -9, -16 + b * 2, 9, -16 + b * 2, 0, 0 + sinf(t * 6) * 3, C(190, 230, 255, 150)); Ci(c, -4, -29 + b * 2, 2, C(30, 40, 90)); Ci(c, 4, -29 + b * 2, 2, C(30, 40, 90)); }
    else if (k == "beast") { El(c, 0, -22 + b, 20, 12, C(130, 90, 60)); Ci(c, 16, -30 + b, 9, C(150, 105, 70)); Tr(c, 14, -37 + b, 20, -37 + b, 17, -46 + b, C(130, 90, 60)); R(c, -16, -14, 5, 14, C(100, 70, 50)); R(c, 8, -14, 5, 14, C(100, 70, 50)); Ln(c, -20, -26 + b, -30, -34 + sinf(t * 5) * 3, 4, C(130, 90, 60)); Ci(c, 19, -31 + b, 1.8f, C(255, 230, 100)); }
    else { Ci(c, 0, -30 + b * 2, 10, C(150, 160, 175)); Ci(c, 0, -30 + b * 2, 4, C(90, 230, 255)); Ln(c, -10, -30 + b * 2, -18, -36 + b * 2, 3, C(110, 120, 135)); Ln(c, 10, -30 + b * 2, 18, -36 + b * 2, 3, C(110, 120, 135)); }
}
void drawEnemy(const EnemyDef& E, float x, float fy, float s, const Pose& p) {
    Ctx c{x, fy, s * (E.boss ? 1.9f : 1.0f), p.flip ? -1.f : 1.f, p.tint, p.alpha}; float t = p.t + E.idx; Col col = C(E.color[0], E.color[1], E.color[2]), dk = shade(col, 0.55f), lt = lerpC(col, C(255, 255, 255), 0.35f); float b = sinf(t * 2.5f) * 2.5f;
    float lunge = 0, lean = 0; if (p.kind == 1) lean = sinf(p.k * 3.14159f) * 14; if (p.kind == 5) { c.alpha *= 1 - p.k; c.y += p.k * 10; } if (p.kind == 3) lean = -5 * (1 - p.k); (void)lunge;
    El(c, 0, 0, 30, 8, C(0, 0, 0, 90));
    if (E.boss) {   // boss presence: dark aura, tattered cape / wings, orbiting shards (drawn behind the body)
        float pr = 0.5f + 0.5f * sinf(t * 2.2f); Ci(c, 0, -80, 62 + pr * 5, alpha(col, 38)); Ci(c, 0, -80, 44, alpha(col, 45));
        float sw = sinf(t * 1.7f) * 5; Qu(c, -16, -96 + b, 16, -96 + b, 40 + sw, -10, -40 + sw, -10, alpha(shade(col, 0.35f), 230)); Tr(c, -40 + sw, -10, -26 + sw, -22, -32 + sw, 0, alpha(shade(col, 0.35f), 230)); Tr(c, 40 + sw, -10, 26 + sw, -22, 32 + sw, 0, alpha(shade(col, 0.35f), 230));
        for (int i = 0; i < 5; i++) { float a = t * 1.3f + i * 1.2566f; Tr(c, cosf(a) * 56 - 5, -84 + sinf(a) * 22 - 9 + b, cosf(a) * 56 + 5, -84 + sinf(a) * 22 - 9 + b, cosf(a) * 56, -84 + sinf(a) * 22 + 10 + b, alpha(lerpC(col, C(255, 255, 255), 0.5f), 220)); } }
    Col eye = E.boss ? C(255, 60, 60) : C(255, 230, 120); const std::string& sh = E.shape;
    if (sh == "beast") { El(c, 0, -28 + b, 28, 16, col); Ci(c, 24 + lean, -38 + b, 13, lt); Tr(c, 20, -48 + b, 28, -48 + b, 24, -62 + b, dk); Tr(c, 30, -34 + b, 40 + lean, -30 + b, 30, -28 + b, dk); R(c, -22, -18, 7, 18, dk); R(c, -8, -18, 7, 18, dk); R(c, 8, -18, 7, 18, dk); R(c, 20, -18, 7, 18, dk); Ln(c, -26, -32 + b, -42, -44 + sinf(t * 5) * 4, 5, col); Ci(c, 28 + lean, -40 + b, 2.5f, eye); }
    else if (sh == "blob") { El(c, 0, -22 + b, 28, 22 - b, col); El(c, 0, -26 + b, 20, 14, alpha(lt, 160)); Ci(c, -8, -28 + b, 4, C(255, 255, 255)); Ci(c, 8, -28 + b, 4, C(255, 255, 255)); Ci(c, -7 + lean * 0.2f, -28 + b, 2, C(20, 20, 30)); Ci(c, 9 + lean * 0.2f, -28 + b, 2, C(20, 20, 30)); for (int i = 0; i < 3; i++) Ci(c, -18 + i * 18, -6, 5 + sinf(t * 3 + i) * 1.5f, alpha(col, 200)); }
    else if (sh == "floating") { float fb = sinf(t * 2) * 8; Ci(c, 0, -62 + fb, 24, alpha(col, 100)); Ci(c, 0, -62 + fb, 17, col); Ci(c, 0, -62 + fb, 9, C(255, 255, 255)); Ci(c, lean * 0.3f, -62 + fb, 5, C(30, 20, 50)); for (int i = 0; i < 4; i++) Ln(c, -12 + i * 8, -44 + fb, -16 + i * 10 + sinf(t * 3 + i) * 5, -14 + fb * 0.5f, 3, alpha(dk, 200)); for (int i = 0; i < 3; i++) { float a = t * 2 + i * 2.1f; Ci(c, cosf(a) * 32, -62 + fb + sinf(a) * 10, 3, alpha(lt, 220)); } }
    else if (sh == "golem") { R(c, -22, -54 + b, 44, 38, col); R(c, -13, -72 + b, 26, 20, lt); R(c, -9, -66 + b, 18, 5, eye); R(c, -20, -18, 16, 18, dk); R(c, 4, -18, 16, 18, dk); R(c, -36, -54 + b, 14, 34, dk); R(c, 22 + lean, -54 + b, 14, 34, dk); Ci(c, 0, -36 + b, 6, alpha(eye, 180)); }
    else if (sh == "winged") { float fl = sinf(t * 6) * 10; El(c, 0, -52 + b, 14, 20, col); Ci(c, lean, -76 + b, 10, lt); Tr(c, 8, -76 + b, 24, -72 + b, 8, -68 + b, C(255, 200, 80)); Qu(c, -6, -60 + b, -50, -86 + fl, -44, -50 + fl * 0.5f, -6, -44 + b, alpha(lt, 230)); Qu(c, 6, -60 + b, 50, -86 + fl, 44, -50 + fl * 0.5f, 6, -44 + b, alpha(lt, 230)); Ln(c, -4, -34 + b, -6, -8, 3, dk); Ln(c, 4, -34 + b, 6, -8, 3, dk); Ci(c, 3 + lean * 0.2f, -78 + b, 2, eye); }
    else if (sh == "serpent") { for (int i = 0; i < 7; i++) { float a = i * 0.7f + t * 2; Ci(c, -30 + i * 9, -10 - i * 5.5f + sinf(a) * 5 + b, 11 - i * 0.3f, i % 2 ? col : dk); } Ci(c, 36 + lean, -52 + b, 13, lt); Tr(c, 44 + lean, -50 + b, 58 + lean, -46 + b, 44 + lean, -44 + b, C(220, 60, 60)); Ci(c, 38 + lean, -56 + b, 2.5f, eye); }
    else if (sh == "tentacle") { Ci(c, 0, -52 + b, 22, col); Ci(c, -6, -54 + b, 6, C(255, 255, 255)); Ci(c, 8, -54 + b, 6, C(255, 255, 255)); Ci(c, -5 + lean * 0.2f, -54 + b, 3, C(30, 10, 40)); Ci(c, 9 + lean * 0.2f, -54 + b, 3, C(30, 10, 40)); for (int i = 0; i < 5; i++) { float sw = sinf(t * 3 + i) * 7; Ln(c, -16 + i * 8, -36 + b, -26 + i * 13 + sw, -10, 5, dk); Ci(c, -26 + i * 13 + sw, -10, 4, lt); } }
    else {  // humanoid
        R(c, -9, -46, 8, 46, dk); R(c, 1, -46, 8, 46, dk); Qu(c, -17 + lean, -92 + b, 17 + lean, -92 + b, 13, -44, -13, -44, col); R(c, -13, -52, 26, 6, lt);
        Ln(c, -17 + lean, -88 + b, -22, -60 + b, 6, dk); Ln(c, 17 + lean, -88 + b, 26 + lean, -62 + b, 6, dk); Ln(c, 26 + lean, -62 + b, 38 + lean, -92 + b - (p.kind == 1 ? 20 : 0), 3, C(190, 190, 205)); Ci(c, lean, -106 + b, 14, lt); El(c, lean, -112 + b, 15, 10, dk); Ci(c, lean + 5, -106 + b, 2.5f, eye); Ci(c, lean - 3, -106 + b, 2.5f, eye); }
    if (E.boss) { gfx.ring(c.x, c.y - 70 * c.s, 60 * c.s, 2, K(c, alpha(eye, 90 + (int)(60 * sinf(t * 3))))); if (sh == "" || (sh != "beast" && sh != "blob" && sh != "floating" && sh != "golem" && sh != "winged" && sh != "serpent" && sh != "tentacle")) { Tr(c, lean - 12, -118 + b, lean + 12, -118 + b, lean, -150 + b, C(255, 215, 90)); Tr(c, lean - 12, -118 + b, lean - 4, -118 + b, lean - 14, -142 + b, C(255, 215, 90)); Tr(c, lean + 12, -118 + b, lean + 4, -118 + b, lean + 14, -142 + b, C(255, 215, 90)); Ci(c, lean + 5, -106 + b, 4.5f, alpha(eye, 255)); Ci(c, lean - 3, -106 + b, 4.5f, alpha(eye, 255)); } }
}
