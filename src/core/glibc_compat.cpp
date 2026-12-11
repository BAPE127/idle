// Link-time shims so a binary built with a newer cross toolchain (glibc 2.38 headers / GCC 13 libstdc++)
// still resolves against the glibc 2.31 shipped on the target firmware. Only compiled for the arm64 build.
#if defined(ED_GLIBC_COMPAT)
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <link.h>
extern "C" {
// glibc 2.36 arc4random (used by libstdc++'s random_device fallback); backed by /dev/urandom.
unsigned int arc4random(void) { unsigned int v = 0; FILE* f = fopen("/dev/urandom", "rb"); if (f) { if (fread(&v, sizeof v, 1, f) != 1) v = 0x9e3779b9u; fclose(f); } return v; }
// glibc 2.35 _dl_find_object (used by GCC 13 libgcc's unwinder), emulated with dl_iterate_phdr.
struct ed_dlfo { unsigned long long flags; void* map_start; void* map_end; void* link_map; void* eh_frame; unsigned long long reserved[7]; };
struct ed_find { uintptr_t pc; ed_dlfo* out; int found; };
static int ed_cb(struct dl_phdr_info* info, size_t, void* d) {
    ed_find* q = (ed_find*)d; uintptr_t lo = ~(uintptr_t)0, hi = 0; void* eh = nullptr; bool in = false;
    for (int i = 0; i < info->dlpi_phnum; i++) { const ElfW(Phdr)& ph = info->dlpi_phdr[i];
        if (ph.p_type == PT_LOAD) { uintptr_t a = info->dlpi_addr + ph.p_vaddr, b = a + ph.p_memsz; if (a < lo) lo = a; if (b > hi) hi = b; if (q->pc >= a && q->pc < b) in = true; }
        else if (ph.p_type == PT_GNU_EH_FRAME) eh = (void*)(info->dlpi_addr + ph.p_vaddr); }
    if (!in) return 0;
    memset(q->out, 0, sizeof(ed_dlfo)); q->out->map_start = (void*)lo; q->out->map_end = (void*)hi; q->out->eh_frame = eh; q->found = 1; return 1;
}
int _dl_find_object(void* pc, struct dl_find_object* result) { ed_find q = {(uintptr_t)pc, (ed_dlfo*)result, 0}; dl_iterate_phdr(ed_cb, &q); return q.found ? 0 : -1; }
char __libc_single_threaded = 0; // 0 = assume multi-threaded (safe: libstdc++ uses atomic refcounts)
// Call glibc 2.31's internal entry points: a plain strtol() call here would be redirected by the 2.38 headers back to __isoc23_strtol (this very function) and recurse forever.
long __strtol_internal(const char*, char**, int, int); long long __strtoll_internal(const char*, char**, int, int);
unsigned long __strtoul_internal(const char*, char**, int, int); unsigned long long __strtoull_internal(const char*, char**, int, int);
long __isoc23_strtol(const char* s, char** e, int b) { return __strtol_internal(s, e, b, 0); }
long long __isoc23_strtoll(const char* s, char** e, int b) { return __strtoll_internal(s, e, b, 0); }
unsigned long __isoc23_strtoul(const char* s, char** e, int b) { return __strtoul_internal(s, e, b, 0); }
unsigned long long __isoc23_strtoull(const char* s, char** e, int b) { return __strtoull_internal(s, e, b, 0); }
}
#endif
