#include "rig.h"
#include "../../third_party/nlohmann/json.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../../third_party/stb/stb_image.h"
#include <map>
#include <fstream>
#include <sstream>
#include <cmath>
using json = nlohmann::json;
std::string g_rigRoot;   // set by main: the data directory

namespace {
std::map<std::string, Rig*> g_rigs; std::map<std::string, bool> g_missing; unsigned g_stamp = 0; const size_t MAXLIVE = 28;
bool readAll(const std::string& p, std::string& out) { std::ifstream f(p, std::ios::binary); if (!f) return false; std::stringstream ss; ss << f.rdbuf(); out = ss.str(); return true; }
int roleOf(const std::string& r) {
    static const char* N[RR_COUNT] = {"root", "torso", "head", "armB_up", "armB_lo", "armF_up", "armF_lo", "armX_up", "armX_lo", "weapon", "offhand", "legB", "legF", "sway", "flap", "orbit"};
    for (int i = 0; i < RR_COUNT; i++) if (r == N[i]) return i; return RR_SWAY;
}
void evict() {
    while (g_rigs.size() > MAXLIVE) { auto victim = g_rigs.begin(); for (auto it = g_rigs.begin(); it != g_rigs.end(); ++it) if (it->second->stamp < victim->second->stamp) victim = it;
        if (victim->second->tex) SDL_DestroyTexture(victim->second->tex); delete victim->second; g_rigs.erase(victim); }
}
Rig* load(const std::string& group, const std::string& id) {
    std::string base = g_rigRoot + "/art/" + group + "/" + id, js, png; if (!readAll(base + ".json", js) || !readAll(base + ".png", png)) return nullptr;
    json j = json::parse(js, nullptr, false); if (j.is_discarded()) return nullptr;
    int w, h, n; unsigned char* px = stbi_load_from_memory((const unsigned char*)png.data(), (int)png.size(), &w, &h, &n, 4); if (!px) return nullptr;
    Rig* r = new Rig(); r->aw = w; r->ah = h; r->unit = j.value("unit", 2.f); r->scale = j.value("scale", 1.f); r->hip = j.value("hip", 86.f); r->tier = j.value("tier", 0); r->weapon = j.value("weapon", std::string());
    for (auto& e : j["nodes"]) { RigNode nd; nd.name = e.value("n", std::string()); nd.parent = e.value("p", -1); nd.ox = e.value("ox", 0.f); nd.oy = e.value("oy", 0.f); nd.role = roleOf(e.value("role", std::string("sway"))); nd.z = e.value("z", 0.f);
        auto rc = e["r"]; nd.rx = rc[0]; nd.ry = rc[1]; nd.rw = rc[2]; nd.rh = rc[3]; nd.pvx = e["pv"][0]; nd.pvy = e["pv"][1]; nd.amp = e.value("a", 0.f); nd.freq = e.value("f", 0.f); nd.ph = e.value("ph", 0.f); nd.sg = e.value("sg", 0); r->nodes.push_back(nd); }
    for (int o : j["order"]) r->order.push_back(o);
    for (auto& v : r->idx) v = -1; for (size_t i = 0; i < r->nodes.size(); i++) { const std::string& nm = r->nodes[i].name; if (nm == "torso") r->idx[0] = (int)i; }
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom(px, w, h, 32, w * 4, SDL_PIXELFORMAT_ABGR8888);
    const char* old = SDL_GetHint(SDL_HINT_RENDER_SCALE_QUALITY); std::string keep = old ? old : "1"; SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    if (s) { r->tex = SDL_CreateTextureFromSurface(gfx.ren, s); SDL_FreeSurface(s); } SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, keep.c_str()); stbi_image_free(px);
    if (!r->tex) { delete r; return nullptr; } SDL_SetTextureBlendMode(r->tex, SDL_BLENDMODE_BLEND); r->ok = true; return r;
}
float lerp(float a, float b, float t) { return a + (b - a) * t; }
struct PoseT { float torso, head, upF, loF, wp, upB, loB, legF, legB, dx, dy; };
float ease(float t) { return t * t * (3 - 2 * t); }
PoseT mix(const PoseT& a, const PoseT& b, float t) { return {lerp(a.torso, b.torso, t), lerp(a.head, b.head, t), lerp(a.upF, b.upF, t), lerp(a.loF, b.loF, t), lerp(a.wp, b.wp, t), lerp(a.upB, b.upB, t), lerp(a.loB, b.loB, t), lerp(a.legF, b.legF, t), lerp(a.legB, b.legB, t), lerp(a.dx, b.dx, t), lerp(a.dy, b.dy, t)}; }
const PoseT IDLE{-4, 5, -38, -52, 112, 20, -35, -13, 15, 0, 0};
}

const Rig* rigFor(const char* group, const std::string& id) {
    static const bool on = getenv("ED_RIGS") != nullptr;   // character library is not wired into the shipped game yet (opt-in while it is being finished)
    if (!on) return nullptr;
    std::string key = std::string(group) + "/" + id; auto it = g_rigs.find(key); if (it != g_rigs.end()) { it->second->stamp = ++g_stamp; return it->second; }
    if (g_missing.count(key)) return nullptr; Rig* r = load(group, id); if (!r) { g_missing[key] = true; return nullptr; } r->stamp = ++g_stamp; g_rigs[key] = r; evict(); return r;
}
void rigShutdown() { for (auto& kv : g_rigs) { if (kv.second->tex) SDL_DestroyTexture(kv.second->tex); delete kv.second; } g_rigs.clear(); }

void drawRig(const Rig& r, float x, float footY, float scale, const Pose& p, int seed, const std::string& weapon, bool melee, Col aura, bool showAura) {
    float t = p.t, dir = p.flip ? -1.f : 1.f, u = scale * r.scale * 0.64f, ku = u / r.unit;
    bool stab = weapon == "spear" || weapon == "dagger", shoot = weapon == "bow" || weapon == "crossbow" || weapon == "firearm" || weapon == "staff" || weapon == "wand" || weapon == "relic";
    PoseT P = IDLE; float breath = sinf(t * 2.4f + seed);
    P.dy = breath * 1.1f; P.torso += breath * 0.8f; P.upF += sinf(t * 2.4f + seed + 0.8f) * 2.0f; P.loF += sinf(t * 2.4f + seed + 1.4f) * 2.5f; P.upB += sinf(t * 2.4f + seed + 2.2f) * 2.0f; P.head += sinf(t * 1.3f + seed) * 1.5f;
    float aStr = 0, aRec = 0, aAnt = 0;
    if (p.kind == 1) {   // attack: anticipation (0-.3) -> strike (.3-.5) -> follow-through (.5-1)
        float k = p.k; aAnt = k < 0.3f ? ease(k / 0.3f) : 1; aStr = k < 0.3f ? 0 : (k < 0.5f ? ease((k - 0.3f) / 0.2f) : 1); aRec = k > 0.5f ? ease((k - 0.5f) / 0.5f) : 0;
        PoseT A, S;
        if (stab) { A = {-8, 4, -18, -50, 164, 30, -40, -6, 20, -5, 0}; S = {10, -4, -78, -12, 168, -10, -60, -22, 22, 14, 0}; }
        else if (shoot) { A = {-6, 3, -50, -40, 70, 24, -30, -10, 16, -2, 0}; S = {5, -2, -74, -22, 20, 6, -70, -16, 20, 3, -2}; }
        else { A = {-12, 6, -150, -70, 150, 36, -30, -8, 18, -4, -2}; S = {16, -8, -24, -34, 138, -14, -70, -22, 26, 10, 2}; }
        PoseT cur = mix(IDLE, A, aAnt); cur = mix(cur, S, aStr); P = mix(cur, IDLE, aRec);
    } else if (p.kind == 2) { float a = sinf(p.k * 3.14159f); PoseT C{-2, -6, -120, -30, 40, -80, -50, -8, 10, 0, -6}; P = mix(IDLE, C, a); P.dy -= a * 8; }
    else if (p.kind == 3) { float a = 1 - p.k; PoseT Hh{-16, -12, 10, -20, 140, 40, -10, -4, 12, -4, 0}; P = mix(IDLE, Hh, a); }
    else if (p.kind == 4) { PoseT V{0, -4, -170, -30, 170, -160, -20, -10, 10, 0, 0}; P = mix(IDLE, V, 0.5f + 0.5f * sinf(t * 5)); P.dy = -fabsf(sinf(t * 6)) * 8; }
    else if (p.kind == 5) { PoseT D{-20, -16, 20, 10, 150, 40, 20, -6, 6, -4, 0}; P = mix(IDLE, D, ease(p.k)); }
    float footDrop = p.kind == 5 ? p.k * 14 : 0, al = p.alpha * (p.kind == 5 ? (1 - p.k) : 1);
    int n = (int)r.nodes.size(); static float wx[64], wy[64], wa[64]; if (n > 64) return;
    for (int i = 0; i < n; i++) {
        const RigNode& nd = r.nodes[i]; float ang = 0, ox = nd.ox, oy = nd.oy;
        switch (nd.role) {
            case RR_TORSO: ang = P.torso; ox += P.dx; oy += P.dy; break;
            case RR_HEAD: ang = P.head; break;
            case RR_ARMF_UP: ang = P.upF; break; case RR_ARMF_LO: ang = P.loF; break; case RR_WEAPON: ang = P.wp; break;
            case RR_ARMB_UP: ang = P.upB; break; case RR_ARMB_LO: ang = P.loB; break; case RR_OFFHAND: ang = 6; break;
            case RR_ARMX_UP: ang = (nd.name[4] == '0' ? 1.f : -1.f) * -20 + sinf(t * 2 + nd.ph) * 4; break; case RR_ARMX_LO: ang = -30 + sinf(t * 2.3f + nd.ph) * 6; break;
            case RR_LEGF: ang = P.legF; break; case RR_LEGB: ang = P.legB; break;
            case RR_FLAP: ang = -nd.sg * nd.amp * (1.6f + 1.2f * (p.kind == 1)) * sinf(t * nd.freq * 3.2f + nd.ph) * 1.0f - nd.sg * 6; break;
            case RR_ORBIT: ox += cosf(t * nd.freq + nd.ph) * nd.amp * 2.6f; oy += sinf(t * nd.freq + nd.ph) * nd.amp * 1.0f; break;
            default: ang = nd.amp * sinf(t * nd.freq * 2 + nd.ph) - P.torso * 0.5f - aStr * nd.amp * 1.4f; break;
        }
        if (nd.parent < 0) { wx[i] = ox; wy[i] = oy; wa[i] = ang; }
        else { float pa = wa[nd.parent] * 0.0174533f, c = cosf(pa), s = sinf(pa); wx[i] = wx[nd.parent] + c * ox - s * oy; wy[i] = wy[nd.parent] + s * ox + c * oy; wa[i] = wa[nd.parent] + ang; }
    }
    auto tx = [&](float X) { return gfx.camOn ? (X - gfx.camX) * gfx.zoom + gfx.camCX : X; }; auto ty = [&](float Y) { return gfx.camOn ? (Y - gfx.camY) * gfx.zoom + gfx.camCY : Y; }; float zm = gfx.camOn ? gfx.zoom : 1.f;
    float fx = x, fy = footY + footDrop * scale + r.hip * u;   // node coords are hip-relative (torso oy = -hip)
    fy = footY + footDrop * scale + r.hip * u;
    if (al > 0.02f) {
        gfx.ellipse(fx, footY + 1, 34 * u, 8 * u, C(0, 0, 0, (int)(90 * al)));
        if (showAura) { float pr = 0.5f + 0.5f * sinf(t * 3); Col ac = aura; for (int i = 0; i < 3; i++) gfx.circle(fx, footY - 78 * u, (66 - i * 14 + pr * 4) * u * (r.tier >= 6 ? 1.2f : 1.f), alpha(ac, (int)((14 + i * 8) * al))); }
        SDL_SetTextureAlphaMod(r.tex, (Uint8)(255 * clampv(al, 0.f, 1.f)));
        float flash = clampv(p.tint, 0.f, 1.f);
        for (int pass = 0; pass < 2; pass++) {
            if (pass == 1) { if (flash < 0.02f) break; SDL_SetTextureBlendMode(r.tex, SDL_BLENDMODE_ADD); SDL_SetTextureColorMod(r.tex, 255, 255, 255); SDL_SetTextureAlphaMod(r.tex, (Uint8)(190 * flash * al)); }
            for (int oi : r.order) { const RigNode& nd = r.nodes[oi]; if (nd.rw <= 0) continue;
                float X = tx(fx + wx[oi] * dir * u), Y = ty(fy + wy[oi] * u); float pvx = dir < 0 ? nd.rw - nd.pvx : nd.pvx;
                SDL_FRect d{X - pvx * ku * zm, Y - nd.pvy * ku * zm, nd.rw * ku * zm, nd.rh * ku * zm}; SDL_Rect s{nd.rx, nd.ry, nd.rw, nd.rh}; SDL_FPoint ctr{pvx * ku * zm, nd.pvy * ku * zm};
                SDL_RenderCopyExF(gfx.ren, r.tex, &s, &d, wa[oi] * dir, &ctr, dir < 0 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE); }
        }
        SDL_SetTextureBlendMode(r.tex, SDL_BLENDMODE_BLEND); SDL_SetTextureAlphaMod(r.tex, 255);
    }
    (void)melee;
}
