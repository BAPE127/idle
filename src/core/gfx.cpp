#include "gfx.h"
#include <fstream>
// SDL_RenderGeometry needs SDL >= 2.0.18. Older headers (e.g. the arm64 sysroot) lack it, so the
// symbol is resolved at runtime; without it the scanline fallback is used.
#if !SDL_VERSION_ATLEAST(2, 0, 18)
struct SDL_Vertex { SDL_FPoint position; SDL_Color color; SDL_FPoint tex_coord; };
#endif
typedef int (*RenderGeomFn)(SDL_Renderer*, SDL_Texture*, const SDL_Vertex*, int, const int*, int);
static RenderGeomFn g_geomFn = nullptr;
static int SDL_RenderGeometryCompat(SDL_Renderer* r, SDL_Texture* t, const SDL_Vertex* v, int nv, const int* i, int ni) { return g_geomFn ? g_geomFn(r, t, v, nv, i, ni) : -1; }
#define SDL_RenderGeometry SDL_RenderGeometryCompat
Gfx gfx;
bool Gfx::init(bool fullscreen, bool soft, const std::string& assets, std::string& err) {
    Uint32 flags = SDL_WINDOW_SHOWN; if (fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    win = SDL_CreateWindow("Eternal Dominion", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCR_W, SCR_H, flags);
    if (!win) { err = SDL_GetError(); return false; }
    ren = SDL_CreateRenderer(win, -1, soft ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { err = SDL_GetError(); return false; }
    SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H); SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_RendererInfo ri; SDL_GetRendererInfo(ren, &ri); software = (ri.flags & SDL_RENDERER_SOFTWARE) != 0; SDL_version v; SDL_GetVersion(&v); g_geomFn = (RenderGeomFn)SDL_LoadFunction(nullptr, "SDL_RenderGeometry"); geom = g_geomFn != nullptr && !getenv("ED_NOGEOM") && !software && (v.major > 2 || v.minor > 0 || v.patch >= 18);
    LOGF("renderer: %s (SDL %d.%d.%d, geometry=%d)", ri.name, v.major, v.minor, v.patch, geom);
    SDL_Surface* s = SDL_LoadBMP((assets + "/font.bmp").c_str()); if (!s) { err = std::string("font.bmp: ") + SDL_GetError(); return false; }
    SDL_Surface* rgba = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, SDL_PIXELFORMAT_RGBA32); SDL_LockSurface(s); SDL_LockSurface(rgba);
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) { Uint8 g; if (s->format->BytesPerPixel == 1) { SDL_Color* pal = s->format->palette->colors; g = pal[((Uint8*)s->pixels)[y * s->pitch + x]].r; } else g = ((Uint8*)s->pixels)[y * s->pitch + x * s->format->BytesPerPixel];
        Uint8* d = (Uint8*)rgba->pixels + y * rgba->pitch + x * 4; d[0] = d[1] = d[2] = 255; d[3] = g; }
    SDL_UnlockSurface(s); SDL_UnlockSurface(rgba); font = SDL_CreateTextureFromSurface(ren, rgba); SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); SDL_FreeSurface(rgba);
    std::ifstream f(assets + "/font.txt"); if (!f) { err = "font.txt missing"; return false; } for (int i = 0; i < 95; i++) f >> adv[i]; f >> cw >> ch >> cols >> fsz; adv[95] = adv[0]; return true;
}
void Gfx::shutdown() { if (font) SDL_DestroyTexture(font); if (ren) SDL_DestroyRenderer(ren); if (win) SDL_DestroyWindow(win); }
void Gfx::begin(Col c) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255); SDL_RenderClear(ren); }
void Gfx::end() { SDL_RenderPresent(ren); }
void Gfx::rect(float x, float y, float w, float h, Col c) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); if (camOn) { x = (x - camX) * zoom + camCX; y = (y - camY) * zoom + camCY; w *= zoom; h *= zoom; } SDL_FRect r{x, y, w, h}; SDL_RenderFillRectF(ren, &r); }
void Gfx::rectLine(float x, float y, float w, float h, Col c, int t) { rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c); }
void Gfx::fan(const SDL_FPoint* p0, int n, Col c) {
    if (n < 3) return; static SDL_FPoint tp[64]; const SDL_FPoint* p = p0; if (camOn) { n = std::min(n, 64); for (int i = 0; i < n; i++) tp[i] = {(p0[i].x - camX) * zoom + camCX, (p0[i].y - camY) * zoom + camCY}; p = tp; }
    if (geom) { static std::vector<SDL_Vertex> v; static std::vector<int> idx; v.resize(n); idx.resize((n - 2) * 3); for (int i = 0; i < n; i++) { v[i].position = p[i]; v[i].color = c; v[i].tex_coord = {0, 0}; }
        for (int i = 0; i < n - 2; i++) { idx[i * 3] = 0; idx[i * 3 + 1] = i + 1; idx[i * 3 + 2] = i + 2; } SDL_RenderGeometry(ren, nullptr, v.data(), n, idx.data(), (n - 2) * 3); return; }
    // fallback: scanline fill for convex polygons
    float miny = p[0].y, maxy = p[0].y; for (int i = 1; i < n; i++) { miny = std::min(miny, p[i].y); maxy = std::max(maxy, p[i].y); } SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    for (int y = (int)miny; y <= (int)maxy; y++) { float xl = 1e9f, xr = -1e9f; for (int i = 0; i < n; i++) { SDL_FPoint a = p[i], b = p[(i + 1) % n]; if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) { float x = a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x); xl = std::min(xl, x); xr = std::max(xr, x); } } if (xr >= xl) SDL_RenderDrawLineF(ren, xl, (float)y, xr, (float)y); }
}
void Gfx::poly(const float* xy, int n, Col c) { SDL_FPoint p[32]; n = std::min(n, 32); for (int i = 0; i < n; i++) p[i] = {xy[i * 2], xy[i * 2 + 1]}; fan(p, n, c); }
void Gfx::tri(float x1, float y1, float x2, float y2, float x3, float y3, Col c) { SDL_FPoint p[3] = {{x1, y1}, {x2, y2}, {x3, y3}}; fan(p, 3, c); }
void Gfx::quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, Col c) { SDL_FPoint p[4] = {{x1, y1}, {x2, y2}, {x3, y3}, {x4, y4}}; fan(p, 4, c); }
void Gfx::rrect(float x, float y, float w, float h, float r, Col c) {
    r = std::min(r, std::min(w, h) / 2); if (r < 1.5f) { rect(x, y, w, h, c); return; } SDL_FPoint p[28]; int n = 0; const int S = 5;
    float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
    for (int k = 0; k < 4; k++) for (int i = 0; i <= S; i++) { float a = (k * 90 + i * 90.0f / S - 90) * 3.14159265f / 180; p[n++] = {cx[k] + cosf(a) * r, cy[k] + sinf(a) * r}; }
    fan(p, n, c);
}
void Gfx::rrectLine(float x, float y, float w, float h, float r, Col c, int t) {   // outline = outer rrect minus inner via stroke segments
    r = std::min(r, std::min(w, h) / 2); const int S = 5; float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r}; float px = 0, py = 0; bool first = true, have = false; float fx = 0, fy = 0;
    for (int k = 0; k < 4; k++) for (int i = 0; i <= S; i++) { float a = (k * 90 + i * 90.0f / S - 90) * 3.14159265f / 180; float X = cx[k] + cosf(a) * r, Y = cy[k] + sinf(a) * r; if (!first) line(px, py, X, Y, c, (float)t); else { fx = X; fy = Y; have = true; } first = false; px = X; py = Y; }
    if (have) line(px, py, fx, fy, c, (float)t);
}
void Gfx::grad(float x, float y, float w, float h, Col t, Col b) {
    if (camOn) { x = (x - camX) * zoom + camCX; y = (y - camY) * zoom + camCY; w *= zoom; h *= zoom; }
    if (geom) { SDL_Vertex v[4]; v[0].position = {x, y}; v[1].position = {x + w, y}; v[2].position = {x + w, y + h}; v[3].position = {x, y + h}; v[0].color = v[1].color = t; v[2].color = v[3].color = b; for (auto& q : v) q.tex_coord = {0, 0}; int idx[6] = {0, 1, 2, 0, 2, 3}; SDL_RenderGeometry(ren, nullptr, v, 4, idx, 6); return; }
    bool sv = camOn; camOn = false; int n = std::max(1, (int)(h / 4)); for (int i = 0; i < n; i++) rect(x, y + h * i / n, w, h / n + 1, lerpC(t, b, (float)i / n)); camOn = sv;
}
void Gfx::gradH(float x, float y, float w, float h, Col l, Col r) {
    if (camOn) { x = (x - camX) * zoom + camCX; y = (y - camY) * zoom + camCY; w *= zoom; h *= zoom; }
    if (geom) { SDL_Vertex v[4]; v[0].position = {x, y}; v[1].position = {x + w, y}; v[2].position = {x + w, y + h}; v[3].position = {x, y + h}; v[0].color = v[3].color = l; v[1].color = v[2].color = r; for (auto& q : v) q.tex_coord = {0, 0}; int idx[6] = {0, 1, 2, 0, 2, 3}; SDL_RenderGeometry(ren, nullptr, v, 4, idx, 6); return; }
    bool sv = camOn; camOn = false; int n = std::max(1, (int)(w / 4)); for (int i = 0; i < n; i++) rect(x + w * i / n, y, w / n + 1, h, lerpC(l, r, (float)i / n)); camOn = sv;
}
void Gfx::ellipse(float cx, float cy, float rx, float ry, Col c) { int n = clampv((int)(std::max(rx, ry) * 0.6f), 10, 28); SDL_FPoint p[28]; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; p[i] = {cx + cosf(a) * rx, cy + sinf(a) * ry}; } fan(p, n, c); }
void Gfx::circle(float cx, float cy, float r, Col c) { ellipse(cx, cy, r, r, c); }
void Gfx::ring(float cx, float cy, float r, float th, Col c) { int n = clampv((int)(r * 0.8f), 12, 40); float px = cx + r, py = cy; for (int i = 1; i <= n; i++) { float a = i * 6.2831853f / n; float X = cx + cosf(a) * r, Y = cy + sinf(a) * r; line(px, py, X, Y, c, th); px = X; py = Y; } }
void Gfx::line(float x1, float y1, float x2, float y2, Col c, float th) {
    if (th <= 1.2f && !camOn) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); SDL_RenderDrawLineF(ren, x1, y1, x2, y2); return; }
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy); if (l < 0.01f) return; float nx = -dy / l * th / 2, ny = dx / l * th / 2; quad(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, c);
}
void Gfx::star(float cx, float cy, float r, Col c, int pts) { float p[40]; int n = pts * 2; for (int i = 0; i < n; i++) { float a = -1.5708f + i * 3.14159265f / pts, rr = (i & 1) ? r * 0.45f : r; p[i * 2] = cx + cosf(a) * rr; p[i * 2 + 1] = cy + sinf(a) * rr; } // star is concave: draw as fan from centre
    SDL_FPoint q[42]; q[0] = {cx, cy}; for (int i = 0; i <= n; i++) q[i + 1] = {p[(i % n) * 2], p[(i % n) * 2 + 1]}; fan(q, n + 2, c); }
float Gfx::textW(const std::string& s, float size) { float w = 0, k = size / fsz; for (unsigned char c : s) if (c >= 32 && c < 127) w += adv[c - 32] * k; return w; }
void Gfx::text(const std::string& s, float x, float y, float size, Col c, Align a) {
    if (a == AL_CENTER) x -= textW(s, size) / 2; else if (a == AL_RIGHT) x -= textW(s, size);
    if (camOn) { x = (x - camX) * zoom + camCX; y = (y - camY) * zoom + camCY; size *= zoom; bool sv = camOn; camOn = false; a = AL_LEFT; text(s, x, y, size, c, a); camOn = sv; return; }
    float k = size / fsz; SDL_SetTextureColorMod(font, c.r, c.g, c.b); SDL_SetTextureAlphaMod(font, c.a);
    for (unsigned char ch : s) { if (ch < 32 || ch >= 127) { if (ch == '\t') x += size; continue; } int i = ch - 32; SDL_Rect src{(i % cols) * cw, (i / cols) * this->ch, cw, this->ch}; SDL_FRect dst{x - 4 * k, y - 2 * k, cw * k, this->ch * k}; SDL_RenderCopyF(ren, font, &src, &dst); x += adv[i] * k; }
}
void Gfx::textShadow(const std::string& s, float x, float y, float size, Col c, Align a) { text(s, x + std::max(1.f, size / 16), y + std::max(1.f, size / 16), size, C(0, 0, 0, c.a * 3 / 4), a); text(s, x, y, size, c, a); }
int Gfx::wrap(const std::string& s, float x, float y, float w, float size, Col c, float lh, int maxLines, bool draw) {
    if (lh <= 0) lh = size * 1.25f; std::string line, word; int lines = 0; auto flush = [&]() { if (draw) text(line, x, y + lines * lh, size, c); lines++; line.clear(); };
    for (size_t i = 0; i <= s.size(); i++) { char ch = i < s.size() ? s[i] : ' ';
        if (ch == ' ' || ch == '\n') { std::string t = line.empty() ? word : line + " " + word; if (textW(t, size) > w && !line.empty()) { flush(); if (lines >= maxLines) return lines; line = word; } else line = t; word.clear(); if (ch == '\n') { flush(); if (lines >= maxLines) return lines; } }
        else word += ch; }
    if (!line.empty()) flush(); return lines;
}
void Gfx::clip(float x, float y, float w, float h) { SDL_Rect r{(int)x, (int)y, (int)w, (int)h}; SDL_RenderSetClipRect(ren, &r); }
void Gfx::unclip() { SDL_RenderSetClipRect(ren, nullptr); }
bool Gfx::saveShot(const std::string& path) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, SCR_W, SCR_H, 32, SDL_PIXELFORMAT_ARGB8888); if (!s) return false;
    SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch); bool ok = SDL_SaveBMP(s, path.c_str()) == 0; SDL_FreeSurface(s); return ok;
}
