#pragma once
#include <SDL.h>
#include "util.h"
typedef SDL_Color Col;
static inline Col C(int r, int g, int b, int a = 255) { return Col{(Uint8)clampv(r, 0, 255), (Uint8)clampv(g, 0, 255), (Uint8)clampv(b, 0, 255), (Uint8)clampv(a, 0, 255)}; }
static inline Col alpha(Col c, int a) { c.a = (Uint8)clampv(a, 0, 255); return c; }
static inline Col lerpC(Col a, Col b, float t) { return C((int)(a.r + (b.r - a.r) * t), (int)(a.g + (b.g - a.g) * t), (int)(a.b + (b.b - a.b) * t), (int)(a.a + (b.a - a.a) * t)); }
static inline Col shade(Col c, float k) { return C((int)(c.r * k), (int)(c.g * k), (int)(c.b * k), c.a); }
static inline Col fromArr(const uint8_t* p, int a = 255) { return C(p[0], p[1], p[2], a); }
enum Align { AL_LEFT = 0, AL_CENTER = 1, AL_RIGHT = 2 };
const int SCR_W = 1280, SCR_H = 720;

class Gfx {
public:
    SDL_Window* win = nullptr; SDL_Renderer* ren = nullptr; SDL_Texture* font = nullptr; int adv[96]; int cw = 48, ch = 56, cols = 16, fsz = 40; bool geom = false; bool software = false; bool aa = true; int quality = 1;   // quality: 0 = flat (fast), 1 = outlined + cel shaded
    // world camera: when camOn, all draws are transformed: screen = (world - cam) * zoom + camC (UI is drawn with camOn=false)
    bool camOn = false; float camX = SCR_W / 2.f, camY = SCR_H / 2.f, camCX = SCR_W / 2.f, camCY = SCR_H / 2.f, zoom = 1;
    void camera(float cx, float cy, float z, float shx = 0, float shy = 0) { camX = cx; camY = cy; camCX = SCR_W / 2.f + shx; camCY = SCR_H / 2.f + shy; zoom = z; camOn = true; } void cameraOff() { camOn = false; }
    bool init(bool fullscreen, bool soft, const std::string& assets, std::string& err);
    void shutdown();
    void begin(Col c); void end();
    void rect(float x, float y, float w, float h, Col c);
    void rectLine(float x, float y, float w, float h, Col c, int t = 1);
    void rrect(float x, float y, float w, float h, float r, Col c);
    void rrectLine(float x, float y, float w, float h, float r, Col c, int t = 2);
    void grad(float x, float y, float w, float h, Col top, Col bot);
    void gradH(float x, float y, float w, float h, Col l, Col r);
    void circle(float cx, float cy, float r, Col c); void ring(float cx, float cy, float r, float th, Col c);
    void ellipse(float cx, float cy, float rx, float ry, Col c);
    void poly(const float* xy, int n, Col c);                         // convex polygon (triangle fan)
    void shape(const SDL_FPoint* p, int n, Col c);                    // any simple (also concave) polygon, screen/world coords
    void capsule(float x1, float y1, float x2, float y2, float r1, float r2, Col c);
    void tri(float x1, float y1, float x2, float y2, float x3, float y3, Col c);
    void quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, Col c);
    void line(float x1, float y1, float x2, float y2, Col c, float th = 1);
    void star(float cx, float cy, float r, Col c, int pts = 5);
    void text(const std::string& s, float x, float y, float size, Col c, Align a = AL_LEFT);
    void textShadow(const std::string& s, float x, float y, float size, Col c, Align a = AL_LEFT);
    float textW(const std::string& s, float size);
    std::string fit(const std::string& s, float size, float maxW) { if (textW(s, size) <= maxW) return s; std::string t = s; while (t.size() > 3 && textW(t + "...", size) > maxW) t.pop_back(); return t + "..."; }   // truncate with an ellipsis
    float fitSize(const std::string& s, float size, float maxW) { float w = textW(s, size); return w > maxW && w > 0 ? size * maxW / w : size; }   // shrink a heading to fit a width
    // developer text-layout check (--textcheck): records every text rect of the frame, reports overlaps and off-screen text
    struct TRect { float x, y, w, h; int a; std::string s; int layer; }; int tlayer = 0; bool trecord = false; std::vector<TRect> trects; int textReport(const std::string& tag);
    int wrap(const std::string& s, float x, float y, float w, float size, Col c, float lh = 0, int maxLines = 99, bool draw = true);   // returns lines
    void clip(float x, float y, float w, float h); void unclip();
    bool saveShot(const std::string& path);
private:
public:
    void fan(const SDL_FPoint* pts, int n, Col c, bool convex = true);
};
extern Gfx gfx;
