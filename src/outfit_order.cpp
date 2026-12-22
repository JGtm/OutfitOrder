// Outfit Order: the outfits of the trunk keep their place in the wheel (GTA VI v1.0.2.1, VISE plugin).
//
// When the wheel opens, the game's "gamemodes" script lists the outfits of the trunk in order, except the one being worn,
// which it inserts at the front. The script has both ways side by side: "worn: insert at 0" and "not worn: add at the end".
// This plugin makes it always take the second one, for saved or story outfits and for single garments (two places).
// The wheel still opens on the worn outfit: the script keeps the position of the last item added.
// Only the display changes: nothing is written to disk or to the save. Log: outfit_order.log next to the plugin.
//
// How the script is found and when it is safe to write comes from Vausito's Extended Trunk Outfits (MIT).
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
typedef unsigned char u8; typedef unsigned long long u64;

static const u64 STEP = 0x100000;                 // scripts are loaded at multiples of 1 MB
static const u64 AT = 0x180 + 0x22E92F;           // the function that lists the outfits: script base + AT
static const unsigned LEN = 0x5B8;
static const u64 WHOLE = 0x8CC9BF7ACE7D84C2ULL, FIRST16 = 0x3507932A684A2D12ULL;  // FNV-1a 64 of the original function, and of its start
struct Site { unsigned pos; u8 was[3], now[3]; }; // "load the list position" becomes "jump to: add at the end"
static const Site g_sites[2] = {
    {0x22EB8B - 0x22E92F, {0xDC, 0x32, 0xA4}, {0x69, 0x19, 0x80}},
    {0x22ECCB - 0x22E92F, {0xDC, 0x32, 0xA4}, {0x69, 0x19, 0x53}},
};

static char g_log[MAX_PATH];
static void say(const char* f, ...) {
    char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
    SYSTEMTIME t; GetLocalTime(&t);
    if (FILE* o = fopen(g_log, "a")) { fprintf(o, "%02d:%02d:%02d.%03d %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, b); fclose(o); }
}
// Copies memory without raising an exception: the runner logs every access violation.
static bool peek(u64 a, void* to, size_t n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), (void*)a, to, n, &got) && got == n; }
static u64 fnv(const u8* p, unsigned n) { u64 x = 0xcbf29ce484222325ULL; for (unsigned i = 0; i < n; i++) x = (x ^ p[i]) * 0x100000001b3ULL; return x; }

// 0 = not this script (or changed by something else); 1 = original; 2 = changed by us; 3 = only one place changed
static int state(u64 base) {
    u8 p[LEN]; if (!peek(base + AT, p, LEN)) return 0;
    int done = 0;
    for (const Site& s : g_sites) if (!memcmp(p + s.pos, s.now, 3)) { done++; memcpy(p + s.pos, s.was, 3); }
    return fnv(p, LEN) != WHOLE ? 0 : done == 0 ? 1 : done == 2 ? 2 : 3;
}
static bool put(u64 base) {
    __try {
        for (const Site& s : g_sites) {  // the 3 bytes sit in one aligned group of 8: changed in one go
            u64 a = base + AT + s.pos; volatile LONG64* q = (volatile LONG64*)(a & ~7ULL); unsigned k = (unsigned)(a & 7);
            if (k > 5) return false;
            LONG64 old = *q, neu = old; memcpy((u8*)&neu + k, s.now, 3);
            if (memcmp((u8*)&old + k, s.was, 3) || InterlockedCompareExchange64(q, neu, old) != old) return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return state(base) == 2;
}

// Goes through the memory once. Only pages already in RAM are read, so the game does not use more memory.
static u64 search(u64 skip, int* originals) {
    static PSAPI_WORKING_SET_EX_INFORMATION w[1024]; int n = 0; unsigned rounds = 0; u64 hit = 0, a = 0; *originals = 0; MEMORY_BASIC_INFORMATION m;
    auto flush = [&] {
        if (n && K32QueryWorkingSetEx(GetCurrentProcess(), w, n * sizeof w[0]))
            for (int i = 0; i < n; i++) {
                u8 q[16]; u64 at = (u64)w[i].VirtualAddress, base = at - AT;
                if (base == skip || !w[i].VirtualAttributes.Valid || !peek(at, q, 16) || fnv(q, 16) != FIRST16) continue;
                if (state(base) == 1) { hit = base; ++*originals; }
            }
        n = 0; if (++rounds % 16 == 0) Sleep(1);
    };
    const DWORD ok = PAGE_READWRITE | PAGE_READONLY | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    while (VirtualQuery((void*)a, &m, sizeof m) == sizeof m) {
        u64 r0 = (u64)m.BaseAddress, r1 = r0 + m.RegionSize; if (r1 <= a) break;
        if (m.State == MEM_COMMIT && m.Type != MEM_IMAGE && (m.Protect & ok) && !(m.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE)))
            for (u64 b = r0 > AT ? (r0 - AT + STEP - 1) & ~(STEP - 1) : STEP; b + AT + 16 <= r1; b += STEP) {
                if (n == 1024) flush();
                w[n++].VirtualAddress = (void*)(b + AT);
            }
        a = r1;
    }
    flush();
    return hit;
}

// Writing while the game is still loading a script crashes it: the script must stay the same for 5 s first.
static DWORD WINAPI worker(LPVOID) {
    u64 at = 0; int last = 0; bool failed = false, told = false; DWORD t0 = GetTickCount(), since = t0, looked = t0 - 5000;
    for (;; Sleep(500)) {
        DWORD now = GetTickCount(); int st = at ? state(at) : 0;
        if (at && st != last) { last = st; since = now; failed = false; if (!st) say("the script is gone, or something else changed it: looking again"); }
        if (st == 1 && !failed && now - since >= 5000) {
            if (put(at)) { last = 2; since = now; say("script changed at %p, checked OK: outfits keep their place", (void*)at); }
            else { failed = true; say("could not change the script at %p", (void*)at); }
        }
        // the game can load another copy while the old one stays in memory: look again once a minute
        if (st != 1 && now - looked >= (st == 2 ? 60000u : now - since < 300000 ? 5000u : 30000u)) {
            int n; u64 b = search(at, &n); looked = GetTickCount();
            if (n == 1) { at = b; last = 1; since = GetTickCount(); failed = false; say("script found at %p, changing it in 5 s", (void*)at); }
            else if (n > 1) say("%d copies of the script: waiting", n);
        }
        if (!at && !told && now - t0 > 180000) { told = true; say("script not found after 3 minutes (no game loaded yet, or another game version)"); }
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h); GetModuleFileNameA(h, g_log, MAX_PATH);
        char* s = strrchr(g_log, '\\'); if (s) s[1] = 0; strcat_s(g_log, "outfit_order.log");
        remove(g_log); say("Outfit Order 0.1.0 loaded");
        if (HANDLE t = CreateThread(0, 0, worker, 0, 0, 0)) CloseHandle(t);
    }
    return TRUE;
}
