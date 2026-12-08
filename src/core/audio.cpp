#include "audio.h"
#include <SDL.h>
namespace Audio {
static const int RATE = 22050;
static std::vector<int16_t> sfxBank[SFX_COUNT], musBank[MUS_COUNT];
struct Voice { const int16_t* d = nullptr; size_t n = 0, pos = 0; float vol = 0; };
static Voice voices[16]; static int curTrack = -1, nextTrack = -1; static size_t musPos = 0; static float musVol = 0.6f, sfxVol = 0.8f, fade = 1.f; static SDL_AudioDeviceID dev = 0; static bool ok = false;

static inline float tri(float p) { p -= floorf(p); return fabsf(p * 4 - 2) - 1; }
static inline float sqr(float p) { p -= floorf(p); return p < 0.5f ? 1.f : -1.f; }
static inline float saw(float p) { p -= floorf(p); return p * 2 - 1; }
static float noise() { static uint32_t s = 12345; s = s * 1664525u + 1013904223u; return ((s >> 9) & 0xFFFF) / 32768.f - 1; }
template <class F> static std::vector<int16_t> gen(float dur, F f) { std::vector<int16_t> v((size_t)(dur * RATE)); for (size_t i = 0; i < v.size(); i++) { float t = (float)i / RATE; v[i] = (int16_t)(clampv(f(t, dur), -1.f, 1.f) * 20000); } return v; }
static float env(float t, float dur, float a = 0.005f) { float r = (dur - t) / dur; return std::min(t / a, 1.f) * std::max(0.f, r) * std::max(0.f, r); }
static float note(int m) { return 440.f * powf(2.f, (m - 69) / 12.f); }

static void buildSfx() {
    sfxBank[SFX_MOVE] = gen(0.04f, [](float t, float d) { return 0.35f * sqr(t * 900) * env(t, d, 0.001f); });
    sfxBank[SFX_OK] = gen(0.16f, [](float t, float d) { return 0.4f * tri(t * (t < 0.07f ? 660 : 990)) * env(t, d); });
    sfxBank[SFX_BACK] = gen(0.14f, [](float t, float d) { return 0.4f * tri(t * (t < 0.06f ? 520 : 390)) * env(t, d); });
    sfxBank[SFX_HIT] = gen(0.09f, [](float t, float d) { return (0.5f * noise() + 0.4f * sqr(t * 140)) * env(t, d, 0.001f); });
    sfxBank[SFX_CRIT] = gen(0.18f, [](float t, float d) { return (0.5f * noise() + 0.5f * saw(t * (300 - t * 800))) * env(t, d, 0.001f); });
    sfxBank[SFX_HEAL] = gen(0.3f, [](float t, float d) { return 0.35f * sinf(6.283f * (600 + t * 900) * t) * env(t, d, 0.02f); });
    sfxBank[SFX_CAST] = gen(0.28f, [](float t, float d) { return 0.35f * saw(t * (200 + t * 1200)) * env(t, d, 0.01f) + 0.1f * noise() * env(t, d); });
    sfxBank[SFX_ULT] = gen(0.7f, [](float t, float d) { return (0.4f * saw(t * (120 + t * 500)) + 0.3f * sqr(t * (240 + t * 700)) + 0.2f * noise()) * env(t, d, 0.03f); });
    sfxBank[SFX_COIN] = gen(0.2f, [](float t, float d) { return 0.35f * sqr(t * (t < 0.07f ? 1318 : 1760)) * env(t, d, 0.001f); });
    sfxBank[SFX_LEVEL] = gen(0.5f, [](float t, float d) { int n[4] = {72, 76, 79, 84}; int k = std::min(3, (int)(t / 0.1f)); return 0.35f * tri(t * note(n[k])) * env(t, d, 0.005f); });
    sfxBank[SFX_WIN] = gen(1.1f, [](float t, float d) { int n[6] = {67, 72, 76, 79, 76, 84}; int k = std::min(5, (int)(t / 0.17f)); return (0.3f * tri(t * note(n[k])) + 0.15f * sqr(t * note(n[k] - 12))) * env(t, d, 0.005f); });
    sfxBank[SFX_LOSE] = gen(1.0f, [](float t, float d) { int n[4] = {64, 62, 60, 55}; int k = std::min(3, (int)(t / 0.22f)); return 0.35f * tri(t * note(n[k])) * env(t, d, 0.01f); });
    sfxBank[SFX_ORB] = gen(0.9f, [](float t, float d) { return 0.3f * sinf(6.283f * (200 + t * t * 1400) * t) * (0.3f + t / d) * env(t, d, 0.2f); });
    sfxBank[SFX_ERROR] = gen(0.18f, [](float t, float d) { return 0.4f * sqr(t * 150) * env(t, d, 0.001f); });
    for (int r = 0; r < 7; r++) {   // reveal fanfares grow richer with rarity
        float dur = 0.5f + r * 0.18f; sfxBank[SFX_SUMMON + r] = gen(dur, [r](float t, float d) { int base = 60 + r; int n[8] = {0, 4, 7, 12, 16, 19, 24, 28}; int k = std::min(r + 2, std::min(7, (int)(t / 0.1f))); float s = 0.3f * tri(t * note(base + n[k])) + 0.12f * sqr(t * note(base + n[k] - 12)); if (r >= 4) s += 0.12f * sinf(6.283f * note(base + 24) * t) * (t > 0.3f); return s * env(t, d, 0.005f); });
    }
}
static void buildCombatSfx() {
    sfxBank[SFX_SWING] = gen(0.16f, [](float t, float d) { float k = t / d; return 0.5f * noise() * sinf(3.14159f * k) * (0.4f + 0.6f * k) * 0.6f; });
    sfxBank[SFX_SLASH] = gen(0.2f, [](float t, float d) { return (0.45f * noise() * env(t, d, 0.002f) + 0.25f * saw(t * (2400 - t * 6000)) * env(t, d, 0.001f)); });
    sfxBank[SFX_BLUNT] = gen(0.22f, [](float t, float d) { return (0.6f * sinf(6.283f * (110 - t * 250) * t) + 0.35f * noise() * (t < 0.03f ? 1.f : 0.f)) * env(t, d, 0.001f); });
    sfxBank[SFX_ARROW] = gen(0.18f, [](float t, float d) { return 0.35f * sinf(6.283f * (900 - t * 3500) * t) * env(t, d, 0.001f) + 0.2f * noise() * (t < 0.02f ? 1.f : 0.f); });
    sfxBank[SFX_BOLT] = gen(0.3f, [](float t, float d) { return (0.3f * tri(t * (500 + sinf(t * 60) * 80 + t * 900)) + 0.2f * sinf(6.283f * 1500 * t)) * env(t, d, 0.01f); });
    sfxBank[SFX_BOOM] = gen(0.55f, [](float t, float d) { return (0.55f * noise() * expf(-t * 9) + 0.6f * sinf(6.283f * (70 - t * 80) * t) * expf(-t * 4)); });
    sfxBank[SFX_CHARGE] = gen(1.0f, [](float t, float d) { float k = t / d; return (0.3f * saw(t * (80 + k * k * 900)) + 0.2f * sinf(6.283f * (200 + k * 1600) * t) + 0.12f * noise() * k) * (0.15f + k) * 0.7f; });
    sfxBank[SFX_ULTHIT] = gen(0.8f, [](float t, float d) { return (0.5f * noise() * expf(-t * 6) + 0.5f * sinf(6.283f * (55 + 40 * expf(-t * 8)) * t) * expf(-t * 3) + 0.25f * saw(t * 330) * expf(-t * 5)); });
    sfxBank[SFX_WARN] = gen(0.5f, [](float t, float d) { return 0.35f * sqr(t * (t < 0.12f ? 520 : (t < 0.24f ? 0 : 520))) * env(t, d, 0.003f) * ((int)(t * 14) % 2 ? 1.f : 0.3f); });
    sfxBank[SFX_DEATH] = gen(0.4f, [](float t, float d) { return (0.4f * saw(t * (260 - t * 520)) + 0.25f * noise()) * env(t, d, 0.002f); });
    sfxBank[SFX_ROAR] = gen(0.9f, [](float t, float d) { return (0.45f * saw(t * (70 + sinf(t * 18) * 10)) + 0.35f * noise() * sinf(3.14159f * t / d) + 0.2f * sqr(t * 53)) * env(t, d, 0.05f) * 1.3f; });
    sfxBank[SFX_SHIELD] = gen(0.3f, [](float t, float d) { return 0.35f * (tri(t * 880) + tri(t * 1320)) * 0.5f * env(t, d, 0.003f); });
    sfxBank[SFX_BUFF] = gen(0.3f, [](float t, float d) { return 0.3f * sinf(6.283f * (440 + t * 1200) * t) * env(t, d, 0.01f); });
    sfxBank[SFX_STAB] = gen(0.12f, [](float t, float d) { return (0.5f * noise() * env(t, d, 0.001f) + 0.3f * sqr(t * (700 - t * 2500))) * env(t, d, 0.001f); });
}
static void addNote(std::vector<float>& buf, float start, float dur, float freq, int wave, float vol) {
    size_t s = (size_t)(start * RATE), n = (size_t)(dur * RATE); for (size_t i = 0; i < n && s + i < buf.size(); i++) { float t = (float)i / RATE, ph = t * freq; float w = wave == 0 ? tri(ph) : (wave == 1 ? sqr(ph) * 0.5f : (wave == 2 ? sinf(6.283f * ph) : saw(ph) * 0.6f)); float e = std::min(t / 0.01f, 1.f) * expf(-t * (wave == 2 ? 1.5f : 4.f)); buf[s + i] += w * e * vol; }
}
static void buildMusic() {
    struct Spec { int bpm, root; const int* scale; int bars; float arp; bool minor; int prog[4]; };
    static const int MINOR[] = {0, 2, 3, 5, 7, 8, 10}, DOR[] = {0, 2, 3, 5, 7, 9, 10};
    Spec specs[MUS_COUNT] = {{84, 57, MINOR, 8, 0.5f, true, {0, 5, 3, 4}}, {132, 52, DOR, 8, 0.25f, true, {0, 0, 5, 6}}, {72, 60, MINOR, 8, 0.5f, true, {0, 3, 5, 4}}, {150, 48, MINOR, 8, 0.25f, true, {0, 6, 5, 6}}};
    for (int tr = 0; tr < MUS_COUNT; tr++) {
        Spec& sp = specs[tr]; float beat = 60.f / sp.bpm, barLen = beat * 4; float total = barLen * sp.bars; std::vector<float> buf((size_t)(total * RATE) + RATE, 0.f); Rng r(100 + tr);
        for (int b = 0; b < sp.bars; b++) {
            int deg = sp.prog[b % 4]; int rootN = sp.root + sp.scale[deg % 7] - (deg >= 5 ? 12 : 0); float t0 = b * barLen;
            int triad[3] = {rootN, rootN + sp.scale[(deg + 2) % 7] - sp.scale[deg % 7] + (sp.scale[(deg + 2) % 7] < sp.scale[deg % 7] ? 12 : 0), rootN + 7};
            addNote(buf, t0, barLen * 0.98f, note(rootN - 12), 2, 0.5f);
            for (int k = 0; k < 3; k++) addNote(buf, t0, barLen * 0.95f, note(triad[k]), 2, 0.12f);
            int steps = (int)(4 / sp.arp); for (int s = 0; s < steps; s++) { int a = triad[(s * (tr == 1 ? 2 : 1)) % 3] + (s % 4 == 3 ? 12 : 0); addNote(buf, t0 + s * beat * sp.arp, beat * sp.arp * 0.9f, note(a + 12), tr == 1 ? 1 : 0, 0.10f); }
            if (tr == 1 || tr == 3) for (int s = 0; s < 8; s++) { addNote(buf, t0 + s * beat * 0.5f, beat * 0.2f, note(rootN - 12), 1, s % 2 == 0 ? 0.25f : 0.12f); }
            for (int m = 0; m < 4; m++) if (r.chance(tr == 0 ? 0.55 : 0.7)) { int sd = (int)r.range(7); int mn = sp.root + 12 + sp.scale[sd] + (r.chance(0.3) ? 12 : 0); addNote(buf, t0 + m * beat, beat * (r.chance(0.5) ? 1.8f : 0.9f), note(mn), tr == 2 ? 2 : 0, 0.16f); }
        }
        float mx = 0.01f; for (float v : buf) mx = std::max(mx, fabsf(v)); musBank[tr].resize((size_t)(total * RATE)); for (size_t i = 0; i < musBank[tr].size(); i++) musBank[tr][i] = (int16_t)(buf[i] / mx * 15000);
    }
}
static void callback(void*, Uint8* stream, int len) {
    int16_t* out = (int16_t*)stream; int n = len / 2; static std::vector<int> mix; mix.assign(n, 0);
    if (curTrack >= 0 && !musBank[curTrack].empty()) { auto& m = musBank[curTrack]; for (int i = 0; i < n; i++) { mix[i] += (int)(m[musPos] * musVol * fade); if (++musPos >= m.size()) musPos = 0; } }
    if (nextTrack != curTrack) { fade -= n / (RATE * 0.5f); if (fade <= 0) { fade = 0; curTrack = nextTrack; musPos = 0; } } else if (fade < 1.f) fade = std::min(1.f, fade + n / (RATE * 0.5f));
    for (auto& v : voices) if (v.d) { for (int i = 0; i < n && v.pos < v.n; i++) mix[i] += (int)(v.d[v.pos++] * v.vol * sfxVol); if (v.pos >= v.n) v.d = nullptr; }
    for (int i = 0; i < n; i++) out[i] = (int16_t)clampv(mix[i], -32000, 32000);
}
bool init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { LOGF("audio unavailable: %s", SDL_GetError()); return false; }
    SDL_AudioSpec want{}, have{}; want.freq = RATE; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 1024; want.callback = callback;
    dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE | SDL_AUDIO_ALLOW_SAMPLES_CHANGE); if (!dev) { LOGF("audio open failed: %s", SDL_GetError()); return false; }
    if (have.freq != RATE) LOGF("audio device rate %d (expected %d): playback pitch will be off", have.freq, RATE);
    buildSfx(); buildCombatSfx(); buildMusic(); ok = true; SDL_PauseAudioDevice(dev, 0); return true;
}
void shutdown() { if (dev) { SDL_CloseAudioDevice(dev); dev = 0; } ok = false; }
void play(Sfx s, float vol) { if (!ok) return; SDL_LockAudioDevice(dev); Voice* slot = &voices[0]; for (auto& v : voices) { if (!v.d) { slot = &v; break; } if (v.pos > slot->pos) slot = &v; } slot->d = sfxBank[s].data(); slot->n = sfxBank[s].size(); slot->pos = 0; slot->vol = vol; SDL_UnlockAudioDevice(dev); }
void music(Track t) { if (!ok) return; SDL_LockAudioDevice(dev); if (curTrack < 0 && t >= 0) { curTrack = nextTrack = t; musPos = 0; } else nextTrack = t; SDL_UnlockAudioDevice(dev); }
void setVolumes(int m, int s) { musVol = clampv(m, 0, 10) / 10.f * 0.7f; sfxVol = clampv(s, 0, 10) / 10.f; }
}
