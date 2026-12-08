#include "util.h"
#include <cstdarg>
#include <SDL.h>
bool g_verbose = false; bool g_devUlt = false; int g_devCleared = -1;
std::string strf(const char* fmt, ...) { char buf[1024]; va_list a; va_start(a, fmt); vsnprintf(buf, sizeof buf, fmt, a); va_end(a); return buf; }
std::string fmtNum(double v) {
    double a = fabs(v); const char* suf[] = {"", "K", "M", "B", "T", "Qa"}; int i = 0;
    while (a >= 1000 && i < 5) { a /= 1000; i++; }
    if (i == 0) return strf("%lld", (long long)v);
    return strf(a >= 100 ? "%.0f%s" : (a >= 10 ? "%.1f%s" : "%.2f%s"), v < 0 ? -a : a, suf[i]);
}
std::string fmtTime(i64 s) {
    if (s < 0) s = 0; i64 h = s / 3600, m = (s % 3600) / 60;
    if (h > 0) return strf("%lldh %02lldm", (long long)h, (long long)m);
    if (m > 0) return strf("%lldm %02llds", (long long)m, (long long)(s % 60));
    return strf("%llds", (long long)s);
}
uint32_t crc32(const void* data, size_t n) {
    static uint32_t T[256]; static bool init = false;
    if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[i] = c; } init = true; }
    uint32_t c = 0xFFFFFFFFu; const uint8_t* p = (const uint8_t*)data;
    for (size_t i = 0; i < n; i++) c = T[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
i64 nowSec() { return (i64)time(nullptr); }
int dayKey(i64 t) { time_t tt = (time_t)t; struct tm lt; localtime_r(&tt, &lt); return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday; }
int weekKey(i64 t) { time_t tt = (time_t)t; struct tm lt; localtime_r(&tt, &lt); return (lt.tm_year + 1900) * 100 + (lt.tm_yday / 7); }
i64 ticksMs() { return (i64)(SDL_GetPerformanceCounter() * 1000ull / SDL_GetPerformanceFrequency()); }

PerfStats g_perf;
