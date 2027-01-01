/*
 * Čeština pro GTA VI 1.0.2.1 ve WinMacu (mod pro WINMAC_MODS_DIR).
 *
 * Port pro Windows/Wine podle cestina.c od DANOdre (mod pro PengVIn, github.com/DANOdre/cestiny).
 * Háček na text_lookup popsal ViceHook (MIT, github.com/0x000NULL/vicehook), pod PengVInem ho
 * jako první ukázal monej225. Soubory hry se nemění, texty jsou v cestina.bin vedle DLL.
 * Licence: GPL-3.0-or-later (LICENSE).
 *
 * x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -shared -static -o cestina.dll cestina.c
 */
#include <windows.h>
#include <psapi.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { const void *const *vt; const char *text; } Entry;
typedef Entry *(*lookup_fn)(uint64_t *table, uint32_t hash, uint8_t exact, uint64_t *found);
typedef void (*key_fn)(uint32_t *out, uint32_t hash, uint32_t *state);
typedef struct { const uint8_t *start; size_t len; } Section;

static uint32_t N;
static const uint32_t *KEYS;
static Entry *ENTRIES;
static const void *VT[16];
static uintptr_t GET_WORDS;
static uint8_t *LOOKUP;
static const volatile uint32_t *KEY_STATE;
static lookup_fn ORIG;
static key_fn KEY;
static volatile LONG USED;
static WCHAR DIR[1024];

static const uint8_t P_LOOKUP[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55,
                                   0x53, 0x48, 0x83, 0xEC, 0x78, 0xC5, 0xF9, 0x7F, 0x74, 0x24, 0x60,
                                   0x4C, 0x89, 0xCE, 0x44, 0x89, 0xC5, 0x89, 0xD3, 0x48, 0x89, 0xCF};
static const uint8_t P_GET_WORDS[] = {0x48, 0x8B, 0x41, 0x08, 0xC5, 0xF8, 0x57, 0xC0, 0x49, 0x89, 0x40,
                                      0x18, 0xC4, 0xC1, 0x78, 0x11, 0x00, 0x66, 0x41, 0xC7, 0x40, 0x10,
                                      0x00, 0x00, 0x48, 0x83, 0x79, 0x08, 0x00, 0x0F, 0x95, 0xC0, 0xC3};
static const uint8_t P_KEY[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x44, 0x8B, 0x15};
enum { STOLEN = 22 }; /* celé instrukce na začátku text_lookup, žádná není relativní k RIP */

static void say(const char *fmt, ...) {
    WCHAR path[1100];
    char buf[512];
    DWORD done;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf - 2, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n > (int)sizeof buf - 3) n = sizeof buf - 3;
    buf[n++] = '\r', buf[n++] = '\n';
    lstrcpyW(path, DIR), lstrcatW(path, L"cestina.log");
    HANDLE f = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    WriteFile(f, buf, (DWORD)n, &done, NULL);
    CloseHandle(f);
}

/* Hra si naši položku nesmí smazat: žije po celou dobu hry. */
static void *keep(void *self, int flags) { (void)flags; return self; }

static Entry *find(uint32_t key) {
    size_t lo = 0, hi = N;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (KEYS[mid] < key) lo = mid + 1; else hi = mid;
    }
    return lo < N && KEYS[lo] == key ? &ENTRIES[lo] : NULL;
}

static Entry *hook(uint64_t *table, uint32_t hash, uint8_t exact, uint64_t *found) {
    Entry *e = ORIG(table, hash, exact, found);
    if (!e || !e->vt || (uintptr_t)e->vt[1] != GET_WORDS) return e;
    uint32_t key = hash;
    if (!exact) { /* varianta textu: klíč spočítá hra, stejně jako uvnitř text_lookup */
        uint32_t state = *KEY_STATE;
        KEY(&key, hash, &state);
    }
    Entry *cz = find(key);
    if (!cz) return e;
    if (!USED && !InterlockedExchange(&USED, 1)) say("prvni cesky text predan hre");
    return cz;
}

static int section(const uint8_t *base, size_t size, const char *name, Section *out) {
    const IMAGE_NT_HEADERS64 *nt = (const void *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, s++)
        if (!strncmp((const char *)s->Name, name, 8)) {
            out->start = base + s->VirtualAddress, out->len = s->Misc.VirtualSize;
            return s->VirtualAddress < size && out->len <= size - s->VirtualAddress;
        }
    return 0;
}

/* Jediný výskyt vzoru v sekci, jinak NULL. */
static const uint8_t *unique(Section s, const uint8_t *p, size_t len) {
    const uint8_t *hit = NULL, *end = s.start + s.len - len;
    for (const uint8_t *a = s.start; a <= end && (a = memchr(a, p[0], (size_t)(end - a) + 1)); a++)
        if (!memcmp(a, p, len)) {
            if (hit) return NULL;
            hit = a;
        }
    return hit;
}

static int load_texts(void) {
    WCHAR path[1100];
    LARGE_INTEGER size;
    lstrcpyW(path, DIR), lstrcatW(path, L"cestina.bin");
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return say("chybi cestina.bin"), 0;
    HANDLE map = GetFileSizeEx(f, &size) && size.QuadPart > 16 ? CreateFileMappingW(f, NULL, PAGE_READONLY, 0, 0, NULL) : NULL;
    CloseHandle(f);
    const uint8_t *b = map ? MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0) : NULL;
    if (map) CloseHandle(map);
    if (!b) return say("cestina.bin nejde precist"), 0;
    uint32_t n;
    memcpy(&n, b + 4, 4);
    size_t len = (size_t)size.QuadPart, head = 8 + (size_t)n * 8;
    if (memcmp(b, "CZT1", 4) || !n || head >= len || b[len - 1]) return say("cestina.bin je poskozeny"), 0;
    KEYS = (const uint32_t *)(b + 8);
    const uint32_t *offs = KEYS + n;
    ENTRIES = HeapAlloc(GetProcessHeap(), 0, n * sizeof *ENTRIES);
    if (!ENTRIES) return say("malo pameti"), 0;
    for (uint32_t i = 0; i < n; i++) {
        if ((i && KEYS[i] <= KEYS[i - 1]) || offs[i] >= len - head) return say("cestina.bin je poskozeny (zaznam %u)", i), 0;
        ENTRIES[i] = (Entry){VT, (const char *)b + head + offs[i]};
    }
    N = n;
    return 1;
}

static int find_game(const uint8_t *base, size_t size) {
    Section text, rdata;
    int32_t d;
    if (!section(base, size, ".text", &text) || !section(base, size, ".rdata", &rdata)) return 0;
    const uint8_t *l = unique(text, P_LOOKUP, sizeof P_LOOKUP), *g = unique(text, P_GET_WORDS, sizeof P_GET_WORDS);
    if (!l || !g) return 0;
    /* uvnitř text_lookup: +0x94 mov eax,[rip+x] (stav variant), +0xA9 call výpočet klíče */
    if (l[0x94] != 0x8B || l[0x95] != 0x05 || l[0xA9] != 0xE8) return 0;
    memcpy(&d, l + 0x96, 4);
    const uint8_t *state = l + 0x9A + d;
    memcpy(&d, l + 0xAA, 4);
    const uint8_t *key = l + 0xAE + d;
    if (state < base || state + 4 > base + size || key < text.start || key + sizeof P_KEY > text.start + text.len
        || memcmp(key, P_KEY, sizeof P_KEY)) return 0;
    /* tabulka funkcí obyčejného textu: druhá položka je GET_WORDS */
    const uintptr_t *vt = NULL, *end = (const void *)(rdata.start + rdata.len - sizeof VT);
    for (const uintptr_t *a = (const void *)rdata.start; a <= end; a++)
        if (a[1] == (uintptr_t)g && a[0] >= (uintptr_t)text.start && a[0] < (uintptr_t)(text.start + text.len)) { vt = a; break; }
    if (!vt) return 0;
    memcpy(VT, vt, sizeof VT);
    VT[0] = (const void *)keep;
    GET_WORDS = (uintptr_t)g, KEY = (key_fn)(uintptr_t)key, KEY_STATE = (const void *)state, LOOKUP = (uint8_t *)l;
    say("text_lookup na game+0x%llx", (unsigned long long)(l - base));
    return 1;
}

static void jump(uint8_t *at, const void *to) { /* jmp [rip+0]; adresa */
    memcpy(at, "\xFF\x25\0\0\0\0", 6);
    memcpy(at + 6, &to, 8);
}

/* WinMac načítá mody po namapování hry a před jejím spuštěním: text_lookup teď nikdo nevykonává. */
static int install(void) {
    DWORD old;
    uint8_t *t = VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!t) return 0;
    memcpy(t, LOOKUP, STOLEN);
    jump(t + STOLEN, LOOKUP + STOLEN);
    if (!VirtualProtect(t, 4096, PAGE_EXECUTE_READ, &old)) return 0;
    FlushInstructionCache(GetCurrentProcess(), t, 64);
    ORIG = (lookup_fn)(uintptr_t)t;
    if (!VirtualProtect(LOOKUP, STOLEN, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memset(LOOKUP, 0x90, STOLEN);
    jump(LOOKUP, (const void *)hook);
    VirtualProtect(LOOKUP, STOLEN, old, &old);
    FlushInstructionCache(GetCurrentProcess(), LOOKUP, STOLEN);
    return 1;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    DWORD n = GetModuleFileNameW(self, DIR, 1000);
    while (n && DIR[n - 1] != L'\\' && DIR[n - 1] != L'/') n--;
    DIR[n] = 0;
    HMODULE mods[1024];
    DWORD bytes = 0;
    if (!n || !K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &bytes)) return FALSE;
    if (bytes > sizeof mods) bytes = sizeof mods;
    for (DWORD i = 0; i < bytes / sizeof *mods; i++) {
        MODULEINFO mi;
        if (!K32GetModuleInformation(GetCurrentProcess(), mods[i], &mi, sizeof mi) || mi.SizeOfImage < 64u << 20) continue;
        if (!find_game((const uint8_t *)mods[i], mi.SizeOfImage)) continue;
        if (!load_texts()) return FALSE;
        if (!install()) return say("hacek nejde nasadit (chyba %lu)", GetLastError()), FALSE;
        say("hacek nasazen, %u textu", N);
        return TRUE;
    }
    say("hra 1.0.2.1 v pameti nenalezena, texty zustanou anglicky");
    return FALSE;
}
