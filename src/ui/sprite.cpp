#include "sprite.h"
#include "stb_load.h"
#include <map>
#include <fstream>
#include <sstream>
#include <cmath>
extern std::string g_rigRoot;
namespace {
std::map<std::string, Sprite*> g_sp; std::map<std::string, bool> g_none; unsigned g_stamp = 0; const size_t MAXLIVE = 24;
bool readAll(const std::string& p, std::string& out) { std::ifstream f(p, std::ios::binary); if (!f) return false; std::stringstream ss; ss << f.rdbuf(); out = ss.str(); return true; }
void evict() { while (g_sp.size() > MAXLIVE) { auto v = g_sp.begin(); for (auto it = g_sp.begin(); it != g_sp.end(); ++it) if (it->second->stamp < v->second->stamp) v = it; if (v->second->tex) SDL_DestroyTexture(v->second->tex); delete v->second; g_sp.erase(v); } }
float ease(float t) { return t * t * (3 - 2 * t); }
}
const Sprite* spriteFor(const char* group, const std::string& id) {
    std::string key = std::string(group) + "/" + id; auto it = g_sp.find(key); if (it != g_sp.end()) { it->second->stamp = ++g_stamp; return it->second; }
    if (g_none.count(key)) return nullptr; std::string png; if (!readAll(g_rigRoot + "/art/ai/" + group + "/" + id + ".png", png)) { g_none[key] = true; return nullptr; }
    int w, h; unsigned char* px = stbLoadRGBA((const unsigned char*)png.data(), (int)png.size(), &w, &h); if (!px) { g_none[key] = true; return nullptr; }
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_ABGR8888); const char* old = SDL_GetHint(SDL_HINT_RENDER_SCALE_QUALITY); std::string keep = old ? old : "1"; SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    Sprite* sp = new Sprite(); if (s) { sp->tex = SDL_CreateTextureFromSurface(gfx.ren, s); SDL_FreeSurface(s); } SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, keep.c_str()); stbFree(px);
    if (!sp->tex) { delete sp; g_none[key] = true; return nullptr; } SDL_SetTextureBlendMode(sp->tex, SDL_BLENDMODE_BLEND); sp->w = w; sp->h = h; sp->stamp = ++g_stamp; g_sp[key] = sp; evict(); return sp;
}
void spriteShutdown() { for (auto& kv : g_sp) { if (kv.second->tex) SDL_DestroyTexture(kv.second->tex); delete kv.second; } g_sp.clear(); }

float g_enemyTint = 0;
bool drawSprite(const char* group, const std::string& id, float x, float footY, float heightPx, const Pose& p, int seed, bool melee, Col aura, bool showAura) {
    const Sprite* sp = spriteFor(group, id); if (!sp) return false;
    float t = p.t, dir = p.flip ? -1.f : 1.f, k = clampv(p.k, 0.f, 1.f);
    float breath = sinf(t * 2.2f + seed), dx = 0, dy = breath * 1.4f * heightPx / 160.f, rot = sinf(t * 1.3f + seed * 0.7f) * 0.9f, sx = 1 + breath * 0.006f, sy = 1 - breath * 0.012f, lift = 0, al = p.alpha, flash = clampv(p.tint, 0.f, 1.f);
    float u = heightPx / 160.f;
    if (p.kind == 1) { float a = k < 0.3f ? ease(k / 0.3f) : 1, s2 = k < 0.3f ? 0 : (k < 0.5f ? ease((k - 0.3f) / 0.2f) : 1), r = k > 0.5f ? ease((k - 0.5f) / 0.5f) : 0;   // anticipation -> strike -> recover
        float amt = (-6 * a + 30 * s2) * (1 - r); if (!melee) amt *= 0.3f; dx = amt * u; rot += (-3 * a + 9 * s2) * (1 - r) * dir; sy *= 1 + 0.02f * s2 * (1 - r); sx *= 1 + 0.03f * a * (1 - a * 0.0f) * (1 - s2); }
    else if (p.kind == 2) { float a = sinf(k * 3.14159f); lift = a * 12 * u; sy *= 1 + 0.03f * a; sx *= 1 - 0.015f * a; }
    else if (p.kind == 3) { float a = 1 - k; dx = -10 * a * u; rot += -5 * a * dir; }
    else if (p.kind == 4) { lift = fabsf(sinf(t * 6)) * 14 * u; }
    else if (p.kind == 5) { al *= 1 - k; dy += k * 16 * u; rot += 6 * k * dir; }
    float H = heightPx, W = H * sp->w / sp->h;
    float cx = x + dx * dir, by = footY + dy - lift;
    if (al > 0.02f) {
        gfx.ellipse(x, footY + 2, W * 0.32f, 8 * u, C(0, 0, 0, (int)(95 * al)));
        if (showAura) { float pr = 0.5f + 0.5f * sinf(t * 3); for (int i = 0; i < 3; i++) gfx.circle(x, footY - H * 0.5f, (H * 0.52f - i * H * 0.07f + pr * 3), alpha(aura, (int)((12 + i * 7) * al))); }
        auto tx = [&](float X) { return gfx.camOn ? (X - gfx.camX) * gfx.zoom + gfx.camCX : X; }; auto ty = [&](float Y) { return gfx.camOn ? (Y - gfx.camY) * gfx.zoom + gfx.camCY : Y; }; float zm = gfx.camOn ? gfx.zoom : 1.f;
        SDL_FRect d{tx(cx) - W * sx * 0.5f * zm, ty(by) - H * sy * zm, W * sx * zm, H * sy * zm}; SDL_FPoint ctr{W * sx * 0.5f * zm, H * sy * zm};
        SDL_SetTextureAlphaMod(sp->tex, (Uint8)(255 * clampv(al, 0.f, 1.f))); bool nm = g_enemyTint > 0.01f && group[0] == 'e'; SDL_SetTextureColorMod(sp->tex, 255, nm ? (Uint8)(255 - 125 * g_enemyTint) : 255, nm ? (Uint8)(255 - 95 * g_enemyTint) : 255);
        if (nm) { float pr = 0.5f + 0.5f * sinf(t * 2.5f + seed); gfx.circle(x, footY - H * 0.5f, H * 0.42f, alpha(C(200, 20, 70), (int)((9 + 9 * pr) * al))); }
        SDL_RenderCopyExF(gfx.ren, sp->tex, nullptr, &d, rot * dir, &ctr, dir < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE); SDL_SetTextureColorMod(sp->tex, 255, 255, 255);
        if (flash > 0.02f) { SDL_SetTextureBlendMode(sp->tex, SDL_BLENDMODE_ADD); SDL_SetTextureAlphaMod(sp->tex, (Uint8)(170 * flash * al)); SDL_RenderCopyExF(gfx.ren, sp->tex, nullptr, &d, rot * dir, &ctr, dir < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE); SDL_SetTextureBlendMode(sp->tex, SDL_BLENDMODE_BLEND); }
        SDL_SetTextureAlphaMod(sp->tex, 255);
    }
    (void)melee; return true;
}
bool drawSpriteBust(const char* group, const std::string& id, float x, float y, float w, float h, bool dark, float t) {
    const Sprite* sp = spriteFor(group, id); if (!sp) return false;
    // crop the top part of the figure (head + shoulders) to fill the box width, face near the upper third
    float srcW = (float)sp->w, srcH = std::min((float)sp->h, srcW * h / w); srcH = std::min(srcH, sp->h * 0.44f); srcW = srcH * w / h; if (srcW > sp->w) { srcW = (float)sp->w; srcH = srcW * h / w; }
    float srcX = (sp->w - srcW) * 0.5f; SDL_Rect s{(int)srcX, 0, (int)srcW, (int)srcH}; SDL_FRect d{x, y, w, h};
    if (gfx.camOn) { d.x = (d.x - gfx.camX) * gfx.zoom + gfx.camCX; d.y = (d.y - gfx.camY) * gfx.zoom + gfx.camCY; d.w *= gfx.zoom; d.h *= gfx.zoom; }
    SDL_SetTextureColorMod(sp->tex, dark ? 60 : 255, dark ? 60 : 255, dark ? 60 : 255); SDL_RenderCopyF(gfx.ren, sp->tex, &s, &d); SDL_SetTextureColorMod(sp->tex, 255, 255, 255); (void)t; return true;
}
