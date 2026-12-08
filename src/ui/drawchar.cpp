#include "drawchar.h"
#include "rig.h"
#include "sprite.h"
#include "vfx.h"
#include <vector>
#include <initializer_list>
namespace {
struct Ctx { float x, y, s, dir; float tint, alpha; float ys = 1; };
Col K(const Ctx& c, Col col) { if (c.tint > 0) col = lerpC(col, C(255, 255, 255, col.a), c.tint); col.a = (Uint8)(col.a * c.alpha); return col; }
}
static Col rgb(const uint8_t* p) { return C(p[0], p[1], p[2]); }
static void P(const Ctx& c, float ox, float oy, float& X, float& Y) { X = c.x + ox * c.dir * c.s; Y = c.y + oy * c.s * c.ys; }
static Col ink(Col c) { return C((int)(c.r * 0.34f) + 10, (int)(c.g * 0.3f) + 8, (int)(c.b * 0.4f) + 16, c.a); }   // deep tinted outline colour
static float OW(const Ctx& c) { return std::max(1.0f, 1.3f * c.s); }
// A closed polygon (screen coords) drawn as an inked, cel-shaded part: outline, shadow tone, lit core, specular glint.
static void part(const Ctx& c, const SDL_FPoint* pt, int n, Col col, float ow) {
    if (n < 3) return; n = std::min(n, 200); static SDL_FPoint nr[200], o[200], q[200];
    float area = 0, per = 0; for (int i = 0; i < n; i++) { const SDL_FPoint &a = pt[i], &b = pt[(i + 1) % n]; area += a.x * b.y - b.x * a.y; per += hypotf(b.x - a.x, b.y - a.y); }
    float sg = area >= 0 ? 1.f : -1.f; area = fabsf(area) * 0.5f;
    for (int i = 0; i < n; i++) { const SDL_FPoint &a = pt[(i + n - 1) % n], &b = pt[(i + 1) % n]; float tx = b.x - a.x, ty = b.y - a.y, l = hypotf(tx, ty); nr[i] = l > 1e-4f ? SDL_FPoint{ty / l * sg, -tx / l * sg} : SDL_FPoint{0, 0}; }
    Col base = K(c, col);
    for (int i = 0; i < n; i++) o[i] = {pt[i].x + nr[i].x * ow, pt[i].y + nr[i].y * ow};
    bool sa = gfx.aa; gfx.shape(o, n, K(c, ink(col))); gfx.aa = false;   // only the silhouette needs smoothed edges
    struct Restore { bool v; ~Restore() { gfx.aa = v; } } restore{sa};
    float rin = per > 0.01f ? 2 * area / per : 0;
    if (gfx.quality == 0 || rin < 4.2f) { gfx.shape(pt, n, base); return; }
    gfx.shape(pt, n, lerpC(base, C(52, 30, 80, base.a), 0.27f));
    float k1 = rin * 0.26f, sx = -rin * 0.12f, sy = -rin * 0.2f;
    for (int i = 0; i < n; i++) q[i] = {pt[i].x - nr[i].x * k1 + sx, pt[i].y - nr[i].y * k1 + sy};
    gfx.shape(q, n, base);
    if (rin > 9.f) { float k2 = rin * 0.58f, hx = -rin * 0.2f, hy = -rin * 0.33f; for (int i = 0; i < n; i++) q[i] = {pt[i].x - nr[i].x * k2 + hx, pt[i].y - nr[i].y * k2 + hy}; Col hl = lerpC(base, C(255, 250, 235, base.a), 0.3f); hl.a = (Uint8)(hl.a * 0.8f); gfx.shape(q, n, hl); }
}
static void Ci(const Ctx& c, float ox, float oy, float r, Col col) { float X, Y; P(c, ox, oy, X, Y); r *= c.s; int n = clampv((int)(r * 0.9f) + 10, 12, 32); SDL_FPoint q[32]; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; q[i] = {X + cosf(a) * r, Y + sinf(a) * r}; } part(c, q, n, col, OW(c)); }
static void El(const Ctx& c, float ox, float oy, float rx, float ry, Col col) { float X, Y; P(c, ox, oy, X, Y); rx *= c.s; ry *= c.s; int n = clampv((int)(std::max(rx, ry) * 0.9f) + 10, 12, 32); SDL_FPoint q[32]; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; q[i] = {X + cosf(a) * rx, Y + sinf(a) * ry}; } part(c, q, n, col, OW(c)); }
static void Ci0(const Ctx& c, float ox, float oy, float r, Col col) { float X, Y; P(c, ox, oy, X, Y); gfx.circle(X, Y, r * c.s, K(c, col)); }     // flat (no outline): eyes, small details
static void El0(const Ctx& c, float ox, float oy, float rx, float ry, Col col) { float X, Y; P(c, ox, oy, X, Y); gfx.ellipse(X, Y, rx * c.s, ry * c.s, K(c, col)); }
static void R(const Ctx& c, float ox, float oy, float w, float h, Col col) { float X, Y; P(c, ox, oy, X, Y); float W = w * c.s, H = h * c.s; float xl = c.dir > 0 ? X : X - W; float r = std::min(W, H) * 0.34f; SDL_FPoint q[24]; int n = 0; const int S = 4;
    float cx[4] = {xl + W - r, xl + W - r, xl + r, xl + r}, cy[4] = {Y + r, Y + H - r, Y + H - r, Y + r};
    for (int k = 0; k < 4; k++) for (int i = 0; i <= S && n < 24; i++) { float a = (k * 90 + i * 90.f / S - 90) * 3.14159265f / 180; q[n++] = {cx[k] + cosf(a) * r, cy[k] + sinf(a) * r}; }
    part(c, q, n, col, OW(c)); }
static int chaikin(const SDL_FPoint* in, int n, SDL_FPoint* out, int iters) {   // corner cutting: turns a polygon into a soft rounded one
    static SDL_FPoint a[200], b[200]; int m = n; for (int i = 0; i < n; i++) a[i] = in[i];
    for (int it = 0; it < iters; it++) { int k = 0; for (int i = 0; i < m && k + 2 <= 200; i++) { const SDL_FPoint &p0 = a[i], &p1 = a[(i + 1) % m]; b[k++] = {p0.x * 0.75f + p1.x * 0.25f, p0.y * 0.75f + p1.y * 0.25f}; b[k++] = {p0.x * 0.25f + p1.x * 0.75f, p0.y * 0.25f + p1.y * 0.75f}; } m = k; for (int i = 0; i < m; i++) a[i] = b[i]; }
    for (int i = 0; i < m; i++) out[i] = a[i]; return m; }
static void Tr(const Ctx& c, float x1, float y1, float x2, float y2, float x3, float y3, Col col) { SDL_FPoint t[3], q[48]; P(c, x1, y1, t[0].x, t[0].y); P(c, x2, y2, t[1].x, t[1].y); P(c, x3, y3, t[2].x, t[2].y); int n = chaikin(t, 3, q, 2); part(c, q, n, col, OW(c)); }
static void TrS(const Ctx& c, float x1, float y1, float x2, float y2, float x3, float y3, Col col) { SDL_FPoint t[3]; P(c, x1, y1, t[0].x, t[0].y); P(c, x2, y2, t[1].x, t[1].y); P(c, x3, y3, t[2].x, t[2].y); part(c, t, 3, col, OW(c)); }
static void Qu(const Ctx& c, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, Col col) { SDL_FPoint t[4], q[64]; P(c, x1, y1, t[0].x, t[0].y); P(c, x2, y2, t[1].x, t[1].y); P(c, x3, y3, t[2].x, t[2].y); P(c, x4, y4, t[3].x, t[3].y); int n = chaikin(t, 4, q, 2); part(c, q, n, col, OW(c)); }
static void Ln2(const Ctx& c, float x1, float y1, float x2, float y2, float r1, float r2, Col col) {   // tapered limb with round ends
    float a, b, d, e; P(c, x1, y1, a, b); P(c, x2, y2, d, e); r1 *= c.s; r2 *= c.s; float dx = d - a, dy = e - b, l = hypotf(dx, dy), a0 = l < 0.001f ? 0 : atan2f(dy, dx);
    int S = clampv((int)(std::max(r1, r2) * 0.6f) + 3, 4, 8); SDL_FPoint q[40]; int n = 0;
    for (int i = 0; i <= S; i++) { float an = a0 - 1.5708f + 3.14159265f * i / S; q[n++] = {d + cosf(an) * r2, e + sinf(an) * r2}; }
    for (int i = 0; i <= S; i++) { float an = a0 + 1.5708f + 3.14159265f * i / S; q[n++] = {a + cosf(an) * r1, b + sinf(an) * r1}; }
    part(c, q, n, col, OW(c)); }
static void Ln(const Ctx& c, float x1, float y1, float x2, float y2, float th, Col col) { if (th * c.s <= 3.4f) { float a, b, d, e; P(c, x1, y1, a, b); P(c, x2, y2, d, e); gfx.line(a, b, d, e, K(c, col), std::max(1.f, th * c.s)); } else Ln2(c, x1, y1, x2, y2, th * 0.5f, th * 0.5f, col); }
static void Ln0(const Ctx& c, float x1, float y1, float x2, float y2, float th, Col col) { float a, b, d, e; P(c, x1, y1, a, b); P(c, x2, y2, d, e); gfx.line(a, b, d, e, K(c, col), std::max(1.f, th * c.s)); }   // plain stroke (no outline): face lines, hair glints
// Smooth closed blob through control points (Catmull-Rom), local coords.
static void SmP(const Ctx& c, const float* xy, int m, Col col) {
    static SDL_FPoint ctrl[40], out[200]; m = std::min(m, 40); for (int i = 0; i < m; i++) P(c, xy[i * 2], xy[i * 2 + 1], ctrl[i].x, ctrl[i].y);
    const int S = m > 14 ? 3 : 4; int n = 0; if (m * S > 200) return;
    for (int i = 0; i < m; i++) { const SDL_FPoint &p0 = ctrl[(i + m - 1) % m], &p1 = ctrl[i], &p2 = ctrl[(i + 1) % m], &p3 = ctrl[(i + 2) % m];
        for (int s = 0; s < S; s++) { float u = (float)s / S, u2 = u * u, u3 = u2 * u; out[n++] = {0.5f * ((2 * p1.x) + (-p0.x + p2.x) * u + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * u2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * u3), 0.5f * ((2 * p1.y) + (-p0.y + p2.y) * u + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * u2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * u3)}; } }
    part(c, out, n, col, OW(c)); }
static void Sm(const Ctx& c, std::initializer_list<float> v, Col col) { SmP(c, v.begin(), (int)v.size() / 2, col); }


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

static void hairBack(const Ctx& c, const Look& L, Col hc, float hxc, float hyc, float hr, float t) {
    float sw = sinf(t * 2.2f) * 2.5f;
    switch (L.hs % 5) {
    case 1: Sm(c, {hxc - hr * 1.1f, hyc - hr * 0.6f, hxc + hr * 0.2f, hyc - hr * 1.15f, hxc + hr * 1.0f, hyc - hr * 0.3f, hxc + hr * 0.75f + sw, hyc + hr * 1.8f, hxc - hr * 0.2f + sw, hyc + hr * 2.6f, hxc - hr * 1.4f + sw, hyc + hr * 2.2f, hxc - hr * 1.3f, hyc + hr * 0.4f}, shade(hc, 0.8f)); break;
    case 3: Sm(c, {hxc - hr * 0.9f, hyc - hr * 0.6f, hxc - hr * 1.5f, hyc - hr * 0.5f, hxc - hr * 2.4f + sw, hyc + hr * 0.2f, hxc - hr * 2.5f + sw * 1.4f, hyc + hr * 1.7f, hxc - hr * 1.7f + sw, hyc + hr * 0.9f, hxc - hr * 1.0f, hyc + hr * 0.1f}, shade(hc, 0.85f)); break;
    default: break; }
}
static void hairFront(const Ctx& c, const Look& L, Col hc, float hxc, float hyc, float hr) {
    Col hl = lerpC(hc, C(255, 255, 255), 0.4f);
    Sm(c, {hxc - hr * 1.02f, hyc + hr * 0.1f, hxc - hr * 0.98f, hyc - hr * 0.85f, hxc - hr * 0.1f, hyc - hr * 1.22f, hxc + hr * 0.85f, hyc - hr * 0.95f, hxc + hr * 1.03f, hyc - hr * 0.2f, hxc + hr * 0.62f, hyc - hr * 0.62f, hxc + hr * 0.12f, hyc - hr * 0.42f, hxc - hr * 0.5f, hyc - hr * 0.32f}, hc);
    switch (L.hs % 5) {
    case 1: Sm(c, {hxc + hr * 0.74f, hyc - hr * 0.35f, hxc + hr * 1.06f, hyc + hr * 0.2f, hxc + hr * 0.98f, hyc + hr * 1.55f, hxc + hr * 0.72f, hyc + hr * 0.45f}, hc); break;
    case 2: for (int i = 0; i < 5; i++) { float bx = hxc + (i - 2) * hr * 0.4f; TrS(c, bx - hr * 0.22f, hyc - hr * 0.95f, bx + hr * 0.32f, hyc - hr * 0.95f, bx - hr * 0.55f - i * 0.5f, hyc - hr * (1.55f + 0.22f * (i % 2)), hc); } break;
    case 3: Ci(c, hxc - hr * 1.05f, hyc - hr * 0.42f, 2.8f, C(220, 60, 70)); break;
    default: break; }
    Ln0(c, hxc - hr * 0.6f, hyc - hr * 0.88f, hxc + hr * 0.35f, hyc - hr * 0.98f, 2.0f, alpha(hl, 150));
}
void drawHero(const HeroDef& H, float x, float footY, float scale, const Pose& p, int awaken) {
    { float hp = 160.f * scale * H.look.size * (H.rarity >= 6 ? 1.12f : (H.rarity >= 5 ? 1.06f : 1.f));
      if (drawSprite("heroes", H.id, x, footY, hp, p, H.idx, H.melee, elemColor(H.elem), H.look.aura && p.aura)) {
          if (awaken > 0) { float t = p.t; for (int i = 0; i < awaken * 2; i++) { float a = t * 1.6f + i * 3.14159f / awaken; gfx.circle(x + cosf(a) * 38 * scale, footY - 80 * scale + sinf(a) * 14 * scale, 3, alpha(C(255, 255, 255), 200)); } }
          return; } }
    if (const Rig* rg = rigFor("heroes", H.id)) {   // painted rig atlas when present, procedural fallback otherwise
        Col ec = elemColor(H.elem); drawRig(*rg, x, footY, scale, p, H.idx, H.look.wpn, H.melee, ec, H.look.aura && p.aura);
        if (awaken > 0) { float t = p.t; for (int i = 0; i < awaken * 2; i++) { float a = t * 1.6f + i * 3.14159f / awaken; gfx.circle(x + cosf(a) * 38 * scale, footY - 80 * scale + sinf(a) * 14 * scale, 3, alpha(C(255, 255, 255), 200)); } }
        return; }
    const Look& L = H.look; Ctx c{x, footY, scale * L.size * 0.93f, p.flip ? -1.f : 1.f, p.tint, p.alpha, 1.15f}; float t = p.t;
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
    if (L.cape) { float sw = sinf(t * 2 + 1) * 4 - aStr * 7; Col cc = shade(c2, 0.78f);
        Sm(c, {-bw * 0.7f, -98 + yb, bw * 0.7f, -98 + yb, bw * 1.15f + sw * 0.5f, -70, bw * 1.5f + sw, -34, bw * 1.2f + sw * 1.3f, -8, sw, -14, -bw * 1.3f + sw, -6, -bw * 1.55f + sw * 0.8f, -36, -bw * 1.2f, -70}, cc);
        Sm(c, {-bw * 0.4f, -94 + yb, bw * 0.4f, -94 + yb, bw * 0.9f + sw * 0.5f, -60, bw * 1.0f + sw, -24, sw * 0.8f, -22, -bw * 1.0f + sw, -26, -bw * 0.9f, -62}, lerpC(c3, cc, 0.45f)); }
    float lg = p.kind == 1 ? sinf(p.k * 3.14159f) * 4 : 0, tx = lean * 0.5f; const std::string& cl = H.cls; bool robe = cl == "mage" || cl == "cleric" || cl == "summoner", heavy = cl == "warrior" || cl == "guardian";
    float shw = bw * 1.0f, ww = bw * 0.54f, hw = bw * 0.78f; Col pant = shade(c1, 0.62f), boot = shade(c2, 0.5f), slv = robe ? c1 : shade(c1, 0.85f), metal = lerpC(c3, C(205, 214, 228), 0.45f);
    { float sx = -shw * 0.85f + tx, sy = -94 + yb; float sw2 = sinf(t * 2.4f + H.idx) * 1.5f; Ln2(c, sx, sy, sx - 5, sy + 16, 4.8f, 4.0f, slv); Ln2(c, sx - 5, sy + 16, sx - 6 + sw2, sy + 33 + yb * 0.3f, 3.9f, 3.1f, slv); Ln2(c, sx - 6 + sw2, sy + 29, sx - 6 + sw2, sy + 34, 4.3f, 4.3f, c2); Ci(c, sx - 6 + sw2, sy + 37, 3.5f, skin); }   // far arm (behind torso)
    if (!robe) for (int sd = -1; sd <= 1; sd += 2) { float k = sd * bw * 0.42f, ax = sd * bw * 0.46f + (sd < 0 ? -lg : lg);
        Ln2(c, k, -54, k * 1.05f + ax * 0.05f, -32, 8.4f, 6.4f, pant); Ln2(c, k * 1.05f + ax * 0.05f, -32, ax, -11, 6.4f, 5.2f, pant);
        Sm(c, {ax - 6, -20, ax + 5.5f, -20, ax + 6.5f, -9, ax + 15, -4, ax + 14, 2, ax - 8, 2, ax - 7.5f, -9}, boot); R(c, ax - 6.5f, -23, 13, 5.5f, c3); }
    else { float sway = sinf(t * 2.0f + 2) * 2.0f; Sm(c, {-hw, -54, hw, -54, hw * 1.25f + lg, -30, hw * 1.5f + sway, -4, hw * 0.5f, 2, -hw * 0.5f, 2, -hw * 1.5f + sway, -4, -hw * 1.25f - lg, -30}, c1);
        Sm(c, {-hw * 1.5f + sway, -8, 0, -5, hw * 1.5f + sway, -8, hw * 1.5f + sway, -1, 0, 3, -hw * 1.5f + sway, -1}, c2); Sm(c, {-3, -52, 3, -52, 5.5f, -10, 0, -8, -5.5f, -10}, shade(c2, 0.92f));
        for (int k = -1; k <= 1; k += 2) { Ln(c, k * hw * 0.45f, -50, k * hw * 0.95f + sway * 0.5f, -10, 1.4f, alpha(ink(c1), 120)); Ln(c, k * hw * 0.7f, -44, k * hw * 1.2f + sway * 0.7f, -9, 1.2f, alpha(lerpC(c1, C(255, 255, 255), 0.4f), 90)); } }
    Sm(c, {-shw + tx, -97 + yb, -shw * 0.97f + tx, -86 + yb * 0.8f, -ww + tx * 0.6f, -66 + yb * 0.4f, -hw, -49, 0, -45, hw, -49, ww + tx * 0.6f, -66 + yb * 0.4f, shw * 0.97f + tx, -86 + yb * 0.8f, shw + tx, -97 + yb, tx * 0.5f, -103 + yb}, c1);
    if (heavy) { Sm(c, {-ww * 1.05f + tx * 0.6f, -95 + yb, ww * 1.05f + tx * 0.6f, -95 + yb, ww * 0.9f + tx * 0.5f, -68 + yb * 0.4f, tx * 0.4f, -61, -ww * 0.9f + tx * 0.5f, -68 + yb * 0.4f}, metal); Ln(c, tx * 0.6f, -94 + yb, tx * 0.4f, -64, 2.2f, shade(c1, 0.45f)); }
    else if (robe) { Sm(c, {-5 + tx, -100 + yb, 5 + tx, -100 + yb, 3 + tx * 0.5f, -66, -3 + tx * 0.5f, -66}, c2); Ci(c, tx * 0.7f, -84 + yb * 0.7f, 3.4f, c3); }
    else Tr(c, -7 + tx, -100 + yb, 7 + tx, -100 + yb, tx * 0.5f, -76 + yb * 0.6f, c2);
    R(c, -ww * 1.08f + tx * 0.4f, -61 + yb * 0.3f, ww * 2.16f, 6.5f, shade(c3, 0.82f)); Ci(c, tx * 0.3f, -58 + yb * 0.3f, 3.6f, c3);
    if (!robe) Sm(c, {-7, -55, 7, -55, 9, -33, 0, -27, -9, -33}, c2);
    for (int sd = -1; sd <= 1; sd += 2) { if (heavy) El(c, sd * shw + tx, -96 + yb, 11, 8, metal); else El(c, sd * shw * 0.97f + tx, -96 + yb, 7.5f, 6, lerpC(c1, C(255, 255, 255), 0.12f)); }
    if (e == "shoulders") for (int sd = -1; sd <= 1; sd += 2) { TrS(c, sd * shw + tx, -100 + yb, sd * (shw + 12) + tx, -120 + yb, sd * (shw - 4) + tx, -104 + yb, C(150, 160, 175)); El(c, sd * shw + tx, -98 + yb, 9, 7, C(150, 160, 175)); }
    // far arm + weapon (right side of the screen when facing right)
    float hx = bw + 6 + tx + lean, hy = -66 + yb - lift * 1.5f; float wang = 20 + (p.kind == 2 ? -20 : 0) + (p.kind == 4 ? -30 : 0);
    if (p.kind == 1) { if (stab) { wang = 50 - 40 * aAnt + 55 * aStr * (1 - aRec); hx += (-8 * aAnt + 30 * aStr) * (1 - aRec); } else if (shoot) { wang = 20 + 18 * aAnt - 30 * aStr * (1 - aRec); hx += -6 * aAnt * (1 - aStr) + 4 * aStr * (1 - aRec); hy -= 10 * aStr * (1 - aRec); }
        else { wang = 20 + 70 * aAnt - 190 * aStr; if (aRec > 0) wang = (20 + 70 - 190) + (20 - (20 + 70 - 190)) * aRec; hy -= 12 * aAnt * (1 - aStr); } }
    { float sx = shw * 0.85f + tx, sy = -94 + yb, mx = (sx + hx) * 0.5f + 3, my = (sy + hy) * 0.5f + 5; Ln2(c, sx, sy, mx, my, 4.9f, 4.1f, slv); Ln2(c, mx, my, hx, hy, 4.0f, 3.2f, slv); { float ddx = hx - mx, ddy = hy - my, dl = std::max(1.f, hypotf(ddx, ddy)); Ln2(c, hx - ddx / dl * 6, hy - ddy / dl * 6, hx - ddx / dl * 1.5f, hy - ddy / dl * 1.5f, 4.4f, 4.4f, c2); } Ci(c, hx, hy, 3.7f, skin); }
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
    float hyc = -116 + yb + lean * 0.1f, hr = L.body == "small" ? 16.5f : 14.6f, hxc = lean * 0.3f;
    Ln2(c, hxc * 0.6f + tx * 0.4f, hyc + hr * 0.6f, tx, -100 + yb, 5.0f, 6.0f, shade(skin, 0.86f));
    if (L.head == "tentacle") for (int i = -1; i <= 1; i++) Ln(c, hxc + i * 6, hyc - 6, hxc + i * 14 + sinf(t * 3 + i) * 5, hyc - 30, 4, c2);
    bool hooded = L.head == "hood", helmd = L.head == "helm"; if (!hooded && !helmd) hairBack(c, L, hair, hxc, hyc, hr, t);
    if (hooded) Sm(c, {hxc - hr * 1.35f, hyc + hr * 1.35f, hxc - hr * 1.3f, hyc - hr * 0.4f, hxc - hr * 0.6f, hyc - hr * 1.45f, hxc + hr * 0.4f, hyc - hr * 1.7f, hxc + hr * 1.3f, hyc - hr * 0.5f, hxc + hr * 1.3f, hyc + hr * 1.2f, hxc, hyc + hr * 0.7f}, shade(c1, 0.8f));
    El(c, hxc - hr * 0.86f, hyc + 1, hr * 0.2f, hr * 0.27f, shade(skin, 0.92f));
    Sm(c, {hxc - hr * 0.92f, hyc - hr * 0.1f, hxc - hr * 0.78f, hyc - hr * 0.75f, hxc, hyc - hr * 1.0f, hxc + hr * 0.8f, hyc - hr * 0.72f, hxc + hr * 0.97f, hyc - hr * 0.05f, hxc + hr * 0.74f, hyc + hr * 0.66f, hxc + hr * 0.2f, hyc + hr * 1.06f, hxc - hr * 0.5f, hyc + hr * 0.8f}, skin);
    bool cyc = L.head == "eye"; if (cyc) { Ci0(c, hxc + 5, hyc - 1, 6.5f, C(255, 255, 255)); Ci0(c, hxc + 6, hyc - 1, 3.4f, C(200, 30, 60)); Ci0(c, hxc + 6, hyc - 1, 1.6f, C(20, 10, 20)); }
    else { Col irisC = lerpC(c3, C(70, 140, 230), 0.4f), lash = ink(skin); float ey = hyc + hr * 0.1f;
        auto eye = [&](float exx, float sc) { El0(c, exx, ey, hr * 0.25f * sc, hr * 0.32f * sc, C(250, 250, 255)); El0(c, exx + 0.8f, ey + 0.6f, hr * 0.2f * sc, hr * 0.29f * sc, irisC); El0(c, exx + 1.0f, ey + 1.0f, hr * 0.1f * sc, hr * 0.18f * sc, C(25, 20, 40)); Ci0(c, exx - 0.8f, ey - 2.6f * sc, hr * 0.07f * sc + 0.5f, C(255, 255, 255)); Ci0(c, exx + 2.0f, ey + 3.0f * sc, hr * 0.04f * sc + 0.3f, C(255, 255, 255, 200));
            Ln0(c, exx - hr * 0.24f * sc, ey - hr * 0.16f * sc, exx + hr * 0.22f * sc, ey - hr * 0.3f * sc, 1.5f, lash); Ln0(c, exx - hr * 0.16f * sc, ey - hr * 0.5f * sc, exx + hr * 0.2f * sc, ey - hr * 0.58f * sc - 1.0f, 1.2f, alpha(shade(hair, 0.8f), 210)); };
        eye(hxc - hr * 0.06f, 0.8f); eye(hxc + hr * 0.6f, 1.0f); Ln0(c, hxc + hr * 0.3f, hyc + hr * 0.3f, hxc + hr * 0.36f, hyc + hr * 0.42f, 1.2f, alpha(shade(skin, 0.6f), 150));
        Ln0(c, hxc + hr * 0.3f, hyc + hr * 0.6f, hxc + hr * 0.52f, hyc + hr * 0.58f, 1.5f, shade(skin, 0.55f)); El0(c, hxc + hr * 0.62f, hyc + hr * 0.42f, hr * 0.17f, hr * 0.09f, C(255, 130, 140, 70)); }
    if (!hooded && !helmd && !cyc) hairFront(c, L, hair, hxc, hyc, hr); if (!hooded && !helmd && cyc) hairFront(c, L, hair, hxc, hyc - 2, hr);
    if (hooded) Sm(c, {hxc - hr * 1.15f, hyc - hr * 0.25f, hxc - hr * 0.6f, hyc - hr * 1.12f, hxc + hr * 0.6f, hyc - hr * 1.08f, hxc + hr * 1.15f, hyc - hr * 0.25f, hxc + hr * 0.7f, hyc - hr * 0.62f, hxc, hyc - hr * 0.56f, hxc - hr * 0.7f, hyc - hr * 0.62f}, shade(c1, 0.9f));
    if (L.head == "helm") { El(c, hxc, hyc - 3, hr * 1.1f, hr * 1.0f, C(160, 170, 185)); R(c, hxc - hr, hyc - 2, hr * 2, 5, C(40, 40, 55)); TrS(c, hxc - 4, hyc - hr, hxc + 4, hyc - hr, hxc, hyc - hr - 12, c2); }
    if (L.head == "visor") { El(c, hxc, hyc - 3, hr * 1.1f, hr, C(130, 140, 155)); R(c, hxc - hr * 0.9f, hyc - 6, hr * 1.8f, 7, C(90, 230, 255, 230)); }
    if (L.head == "mask") R(c, hxc - hr * 0.9f, hyc, hr * 1.8f, hr * 0.9f, C(230, 230, 235)); if (L.head == "horns") { TrS(c, hxc - hr * 0.8f, hyc - hr * 0.6f, hxc - hr * 0.4f, hyc - hr * 0.9f, hxc - hr * 1.5f, hyc - hr * 2.2f, C(230, 220, 200)); TrS(c, hxc + hr * 0.8f, hyc - hr * 0.6f, hxc + hr * 0.4f, hyc - hr * 0.9f, hxc + hr * 1.5f, hyc - hr * 2.2f, C(230, 220, 200)); }
    if (L.head == "crown") { for (int i = -2; i <= 2; i++) TrS(c, hxc + i * 6 - 3, hyc - hr + 2, hxc + i * 6 + 3, hyc - hr + 2, hxc + i * 6, hyc - hr - 6.5f, C(255, 215, 80)); R(c, hxc - hr * 0.95f, hyc - hr * 0.95f, hr * 1.9f, 3.6f, C(240, 190, 60)); }
    if (L.head == "halo") gfx.ring(c.x + (hxc + 3) * c.dir * c.s, c.y + (hyc - hr - 9) * c.s * c.ys, 13 * c.s, 3 * c.s, K(c, C(255, 240, 140, 230)));
    if (L.head == "antlers") for (int sd = -1; sd <= 1; sd += 2) { Ln(c, hxc + sd * 6, hyc - hr, hxc + sd * 14, hyc - hr - 22, 3, C(150, 110, 70)); Ln(c, hxc + sd * 11, hyc - hr - 12, hxc + sd * 22, hyc - hr - 16, 3, C(150, 110, 70)); Ln(c, hxc + sd * 14, hyc - hr - 22, hxc + sd * 12, hyc - hr - 32, 3, C(150, 110, 70)); }
    if (L.head == "ears") for (int sd = -1; sd <= 1; sd += 2) TrS(c, hxc + sd * hr * 0.9f, hyc - 4, hxc + sd * hr * 0.9f, hyc + 4, hxc + sd * (hr + 14), hyc - 8, skin);
    if (L.head == "antenna") { Ln(c, hxc + 6, hyc - hr, hxc + 10, hyc - hr - 16, 2, C(150, 160, 170)); Ci(c, hxc + 10, hyc - hr - 17, 3, C(255, 80, 80)); }
    if (L.head == "flower") { Ci(c, hxc + 10, hyc - hr + 2, 5, C(255, 120, 170)); Ci(c, hxc + 10, hyc - hr + 2, 2.4f, C(255, 230, 120)); }
    if (e == "leaves") for (int i = 0; i < 4; i++) { float a = t * 1.2f + i * 1.57f; El(c, cosf(a) * 36, -80 + sinf(a) * 16 + yb, 5, 3, C(100, 200, 90, 220)); }
    if (e == "orbs") for (int i = 0; i < 3; i++) { float a = t * 1.8f + i * 2.09f; Ci(c, cosf(a) * 34, -76 + sinf(a) * 10 + yb, 5, alpha(c3, 230)); Ci(c, cosf(a) * 34, -76 + sinf(a) * 10 + yb, 2.5f, C(255, 255, 255, 220)); }
    if (L.wpn == "shield") weaponOn(c, "shield", -bw - 8 + tx, -66 + yb, 0, c3); if (L.wpn == "relic") weaponOn(c, "relic", -bw - 8 + tx, -66 + yb, 0, c3);
    if (p.kind == 2) { float a = sinf(p.k * 3.14159f); gfx.ring(c.x + (hx)*c.dir * c.s, c.y + (hy - 10) * c.s * c.ys, (10 + 22 * p.k) * c.s, 3, K(c, alpha(c3, (int)(200 * a)))); }
}
void drawPortrait(const HeroDef& H, float x, float y, float w, float h, bool dark, float t) {
    gfx.clip(x, y, w, h); if (drawSpriteBust("heroes", H.id, x, y, w, h, dark, t)) { gfx.unclip(); return; } Pose p; p.t = t; p.aura = false; if (dark) p.tint = 0; float s = std::min(w / 120.f, h / 178.f) * 1.0f;
    if (const Rig* rg = rigFor("heroes", H.id)) {   // bust crop: head near the top third, shoulders and weapon arm visible
        bool tiny = h < 90; float ut = tiny ? h * 0.85f / 92.f : h * 0.66f / 150.f, hy = y + h * (tiny ? 0.40f : 0.27f);
        drawHero(H, x + w * 0.5f - 4 * ut, hy + 158 * ut, ut / (rg->scale * 0.64f * H.look.size * 0.0f + rg->scale * 0.64f), p); }
    else drawHero(H, x + w * 0.5f, y + h * 0.96f, s, p);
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
    { Col ac = C(E.color[0], E.color[1], E.color[2]); Pose q = p; q.t += E.idx; if (drawSprite("enemies", E.id, x, fy, 150.f * s * (E.boss ? 1.6f : 1.f), q, E.idx, E.melee, lerpC(ac, C(255, 255, 255), 0.2f), E.boss && p.aura)) return; }
    if (const Rig* rg = rigFor("enemies", E.id)) { Col ac = C(E.color[0], E.color[1], E.color[2]); Pose q = p; q.t += E.idx; drawRig(*rg, x, fy, s * (E.boss ? 1.45f : 1.0f), q, E.idx, rg->weapon, E.melee, lerpC(ac, C(255, 255, 255), 0.2f), E.boss && p.aura); return; }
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
