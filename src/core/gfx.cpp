#include "gfx.h"
#include <fstream>
#include <algorithm>
#include <vector>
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
    SDL_RendererInfo ri; SDL_GetRendererInfo(ren, &ri); software = (ri.flags & SDL_RENDERER_SOFTWARE) != 0; SDL_version v; SDL_GetVersion(&v); g_geomFn = (RenderGeomFn)SDL_LoadFunction(nullptr, "SDL_RenderGeometry"); quality = getenv("ED_LOWFX") ? 0 : 1; geom = g_geomFn != nullptr && !getenv("ED_NOGEOM") && !software && (v.major > 2 || v.minor > 0 || v.patch >= 18);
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
long g_stat[3] = {0, 0, 0};
static void earClip(const SDL_FPoint* p, int n, float area, std::vector<int>& idx) {   // triangulate a simple polygon
    static std::vector<int> V; V.resize(n); for (int i = 0; i < n; i++) V[i] = area > 0 ? i : n - 1 - i;
    int guard = 0;
    while ((int)V.size() > 3 && guard++ < 4000) { int cnt = (int)V.size(); bool clipped = false;
        for (int i = 0; i < cnt; i++) { int a = V[(i + cnt - 1) % cnt], b = V[i], c = V[(i + 1) % cnt];
            float cr = (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x); if (cr <= 1e-5f) continue;
            bool in = false; for (int k = 0; k < cnt && !in; k++) { int q = V[k]; if (q == a || q == b || q == c) continue;
                float d1 = (p[b].x - p[a].x) * (p[q].y - p[a].y) - (p[b].y - p[a].y) * (p[q].x - p[a].x), d2 = (p[c].x - p[b].x) * (p[q].y - p[b].y) - (p[c].y - p[b].y) * (p[q].x - p[b].x), d3 = (p[a].x - p[c].x) * (p[q].y - p[c].y) - (p[a].y - p[c].y) * (p[q].x - p[c].x);
                if (d1 >= 0 && d2 >= 0 && d3 >= 0) in = true; }
            if (in) continue; idx.push_back(a); idx.push_back(b); idx.push_back(c); V.erase(V.begin() + i); clipped = true; break; }
        if (!clipped) break; }
    for (size_t i = 1; i + 1 < V.size(); i++) { idx.push_back(V[0]); idx.push_back(V[i]); idx.push_back(V[i + 1]); }
}
void Gfx::fan(const SDL_FPoint* p0, int n, Col c, bool convex) {
    if (n < 3 || c.a == 0) return; static SDL_FPoint tp[200]; n = std::min(n, 200); const SDL_FPoint* p = p0; if (camOn) { for (int i = 0; i < n; i++) tp[i] = {(p0[i].x - camX) * zoom + camCX, (p0[i].y - camY) * zoom + camCY}; p = tp; }
    float area = 0; for (int i = 0; i < n; i++) { const SDL_FPoint &a = p[i], &b = p[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
    if (!convex) { bool pos = false, neg = false; for (int i = 0; i < n && !(pos && neg); i++) { const SDL_FPoint &a = p[i], &b = p[(i + 1) % n], &c2 = p[(i + 2) % n]; float cr = (b.x - a.x) * (c2.y - b.y) - (b.y - a.y) * (c2.x - b.x); if (cr > 0.001f) pos = true; else if (cr < -0.001f) neg = true; } if (!(pos && neg)) convex = true; }   // convex after all: cheap fan
    if (geom) { static std::vector<SDL_Vertex> v; static std::vector<int> idx; v.clear(); idx.clear(); SDL_Vertex vv; vv.color = c; vv.tex_coord = {0, 0}; for (int i = 0; i < n; i++) { vv.position = p[i]; v.push_back(vv); }
        if (convex) { for (int i = 0; i < n - 2; i++) { idx.push_back(0); idx.push_back(i + 1); idx.push_back(i + 2); } } else earClip(p, n, area, idx);
        if (aa && fabsf(area) > 6) {   // 1px feathered rim (vertex alpha ramps to 0) gives smooth edges
            float sg = area > 0 ? 1.f : -1.f; vv.color.a = 0;
            for (int i = 0; i < n; i++) { const SDL_FPoint &a = p[(i + n - 1) % n], &b = p[(i + 1) % n]; float tx = b.x - a.x, ty = b.y - a.y, l = sqrtf(tx * tx + ty * ty); if (l < 1e-4f) { vv.position = p[i]; } else vv.position = {p[i].x + ty / l * sg * 1.1f, p[i].y - tx / l * sg * 1.1f}; v.push_back(vv); }
            for (int i = 0; i < n; i++) { int j = (i + 1) % n; idx.push_back(i); idx.push_back(j); idx.push_back(n + j); idx.push_back(i); idx.push_back(n + j); idx.push_back(n + i); } }
        SDL_RenderGeometry(ren, nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size()); return; }
    // fallback: even-odd scanline fill (batched spans, half-alpha edge pixels for smoothing)
    float miny = p[0].y, maxy = p[0].y; for (int i = 1; i < n; i++) { miny = std::min(miny, p[i].y); maxy = std::max(maxy, p[i].y); }
    static std::vector<SDL_FRect> body, edge; static std::vector<std::vector<float>> rows; body.clear(); edge.clear();
    int ys = (int)floorf(miny), ye = (int)ceilf(maxy); int R = ye - ys + 1; if (R <= 0 || R > 4000) return; if ((int)rows.size() < R) rows.resize(R); for (int i = 0; i < R; i++) rows[i].clear();
    for (int i = 0; i < n; i++) { const SDL_FPoint &a = p[i], &b = p[(i + 1) % n]; if (a.y == b.y) continue; const SDL_FPoint& lo = a.y < b.y ? a : b; const SDL_FPoint& hi = a.y < b.y ? b : a; float sl = (hi.x - lo.x) / (hi.y - lo.y);
        for (int y = (int)ceilf(lo.y - 0.5f); y < (int)ceilf(hi.y - 0.5f); y++) { int r = y - ys; if (r >= 0 && r < R) rows[r].push_back(lo.x + (y + 0.5f - lo.y) * sl); } }
    for (int r = 0; r < R; r++) { std::vector<float>& xs = rows[r]; if (xs.size() < 2) continue; int y = ys + r; std::sort(xs.begin(), xs.end());
        for (size_t k = 0; k + 1 < xs.size(); k += 2) { float xl = xs[k], xr = xs[k + 1]; if (xr <= xl) continue;
            if (!aa) { body.push_back({xl, (float)y, xr - xl, 1}); continue; }
            float il = ceilf(xl), ir = floorf(xr); if (ir > il) body.push_back({il, (float)y, ir - il, 1}); else { edge.push_back({floorf(xl), (float)y, 1, 1}); continue; }
            if (il - xl > 0.08f) edge.push_back({il - 1, (float)y, 1, 1}); if (xr - ir > 0.08f) edge.push_back({ir, (float)y, 1, 1}); } }
    g_stat[0]++; g_stat[1] += (long)body.size(); g_stat[2] += (long)edge.size();
    if (!body.empty()) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); SDL_RenderFillRectsF(ren, body.data(), (int)body.size()); }
    if (!edge.empty()) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a / 2); SDL_RenderFillRectsF(ren, edge.data(), (int)edge.size()); }
}
void Gfx::shape(const SDL_FPoint* p, int n, Col c) { fan(p, n, c, false); }
void Gfx::capsule(float x1, float y1, float x2, float y2, float r1, float r2, Col c) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy); float a0 = l < 0.001f ? 0 : atan2f(dy, dx); SDL_FPoint q[40]; int n = 0, S = clampv((int)(std::max(r1, r2) * 0.5f), 4, 9);
    for (int i = 0; i <= S; i++) { float a = a0 - 1.5708f + 3.14159265f * i / S; q[n++] = {x2 + cosf(a) * r2, y2 + sinf(a) * r2}; }
    for (int i = 0; i <= S; i++) { float a = a0 + 1.5708f + 3.14159265f * i / S; q[n++] = {x1 + cosf(a) * r1, y1 + sinf(a) * r1}; }
    fan(q, n, c, false);
}
void Gfx::poly(const float* xy, int n, Col c) { SDL_FPoint p[64]; n = std::min(n, 64); for (int i = 0; i < n; i++) p[i] = {xy[i * 2], xy[i * 2 + 1]}; fan(p, n, c, false); }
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
    bool sv = camOn; camOn = false; int n = std::max(1, (int)(h / 3)); for (int i = 0; i < n; i++) { float y0 = floorf(y + h * i / n), y1 = floorf(y + h * (i + 1) / n); if (i == n - 1) y1 = ceilf(y + h); rect(x, y0, w, y1 - y0, lerpC(t, b, (i + 0.5f) / n)); } camOn = sv;
}
void Gfx::gradH(float x, float y, float w, float h, Col l, Col r) {
    if (camOn) { x = (x - camX) * zoom + camCX; y = (y - camY) * zoom + camCY; w *= zoom; h *= zoom; }
    if (geom) { SDL_Vertex v[4]; v[0].position = {x, y}; v[1].position = {x + w, y}; v[2].position = {x + w, y + h}; v[3].position = {x, y + h}; v[0].color = v[3].color = l; v[1].color = v[2].color = r; for (auto& q : v) q.tex_coord = {0, 0}; int idx[6] = {0, 1, 2, 0, 2, 3}; SDL_RenderGeometry(ren, nullptr, v, 4, idx, 6); return; }
    bool sv = camOn; camOn = false; int n = std::max(1, (int)(w / 3)); for (int i = 0; i < n; i++) { float x0 = floorf(x + w * i / n), x1 = floorf(x + w * (i + 1) / n); if (i == n - 1) x1 = ceilf(x + w); rect(x0, y, x1 - x0, h, lerpC(l, r, (i + 0.5f) / n)); } camOn = sv;
}
void Gfx::ellipse(float cx, float cy, float rx, float ry, Col c) { int n = clampv((int)(std::max(rx, ry) * 0.7f) + 8, 12, 40); SDL_FPoint p[40]; for (int i = 0; i < n; i++) { float a = i * 6.2831853f / n; p[i] = {cx + cosf(a) * rx, cy + sinf(a) * ry}; } fan(p, n, c); }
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
    if (trecord && c.a > 60 && !s.empty()) trects.push_back({x, y, textW(s, size), size * 1.12f, c.a, s, tlayer});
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

int Gfx::textReport(const std::string& tag) {
    int bad = 0; auto& v = trects;
    for (size_t i = 0; i < v.size(); i++) { auto& a = v[i];
        if (a.x < -1 || a.x + a.w > SCR_W + 1 || a.y + a.h > SCR_H + 1) { if (a.y > -40) { printf("  [%s] OFFSCREEN \"%s\" x=%.0f..%.0f y=%.0f\n", tag.c_str(), a.s.substr(0, 40).c_str(), a.x, a.x + a.w, a.y); bad++; } }
        for (size_t j = i + 1; j < v.size(); j++) { auto& b = v[j]; if (a.layer != b.layer) continue; if (a.s == b.s && fabsf(a.x - b.x) < 5 && fabsf(a.y - b.y) < 5) continue;   // drop shadows
            float ix = std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x), iy = std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y); if (ix <= 2 || iy <= 2) continue;
            float inter = ix * iy, sm = std::min(a.w * a.h, b.w * b.h); if (sm > 0 && inter / sm > 0.2f && iy > 0.3f * std::min(a.h, b.h)) { printf("  [%s] OVERLAP \"%s\" x \"%s\" (%.0f%%) at %.0f,%.0f\n", tag.c_str(), a.s.substr(0, 34).c_str(), b.s.substr(0, 34).c_str(), 100 * inter / sm, a.x, a.y); bad++; } } }
    return bad;
}
