// Loadout Order (Outfit Order until 0.3.0; its files keep that name): the outfits of the trunk and the weapons keep their place in the wheels, or are sorted (GTA VI v1.0.2.1, VISE plugin).
//
// When the wheel opens, the game's "gamemodes" script lists the outfits of the trunk in order, except the one being worn,
// which it inserts at the front. The script has both ways side by side: "worn: insert at 0" and "not worn: add at the end".
// This plugin makes it always take the second one, for saved or story outfits and for single garments (two places).
// The wheel still opens on the worn outfit: the script keeps the position of the last item added.
//
// Sorting: the first "insert at 0", now unused, becomes a call to a native that only returns the number 32, with the list and
// the selected position as arguments. That native is hooked through VISE: called this way, it sorts the list (wheel.h).
// Without VISE's hooks, the outfits keep the order of the trunk.
// The save is not touched. Settings: OutfitOrder.ini. Log: outfit_order.log. Order of adding and wearing: outfit_order_history.txt.
//
// How the script is found and when it is safe to write comes from Vausito's Extended Trunk Outfits (MIT).
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
typedef unsigned char u8; typedef unsigned u32; typedef unsigned long long u64;

static const u64 STEP = 0x100000;                 // scripts are loaded at multiples of 1 MB
static const u64 AT = 0x180 + 0x22E92F;           // the function that lists the outfits: script base + AT
static const unsigned LEN = 0x5B8;
static const u64 WHOLE = 0x8CC9BF7ACE7D84C2ULL, FIRST16 = 0x3507932A684A2D12ULL;  // FNV-1a 64 of the original function, and of its start
static const u64 KEPT = 0xC5DD4279CEBDF085ULL, SORTED = 0x35BB5692D456B473ULL;    // once the order is kept, then once we are also asked to sort
struct Site { unsigned pos; u8 was[3], now[3]; }; // "load the list position" becomes "jump to: add at the end"
static const Site g_sites[2] = {
    {0x22EB8B - 0x22E92F, {0xDC, 0x32, 0xA4}, {0x69, 0x19, 0x80}},
    {0x22ECCB - 0x22E92F, {0xDC, 0x32, 0xA4}, {0x69, 0x19, 0x53}},
};
// After the loop: "jump to ASK". ASK (in the unused "insert at 0"): native(list, &selected), drop the result, the test that was there, jump back.
static const unsigned ASK_AT = 0x22EB8E - 0x22E92F, HOP_AT = 0x22EDB3 - 0x22E92F;
static const u8 ASK[30] = {0xB7,0x8C,0xAA,0x01,0xF4,0x10,0x1F,0xCD,0xE5,0x69,0x67,0x99,0x0B,0xB5,0x80,0x1E,0x56,0x3B,0xE3,0x21,0xC8,0x5E,0xA7,0xB6,0x2C,0x95,0xFA,0x5E,0xA7,0xB6};
static const u8 HOP[6] = {0x2C,0x95,0x18,0x45,0x3C,0x2D};

static char g_dir[MAX_PATH], g_log[MAX_PATH + 32];
static void say(const char* f, ...) {
    char b[512]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
    SYSTEMTIME t; GetLocalTime(&t);
    if (FILE* o = fopen(g_log, "a")) { fprintf(o, "%02d:%02d:%02d.%03d %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, b); fclose(o); }
}
// Copies memory without raising an exception: the runner logs every access violation.
static bool peek(u64 a, void* to, size_t n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), (void*)a, to, n, &got) && got == n; }
static u64 fnv(const u8* p, unsigned n) { u64 x = 0xcbf29ce484222325ULL; for (unsigned i = 0; i < n; i++) x = (x ^ p[i]) * 0x100000001b3ULL; return x; }

#include "sorting.h"

// 0 = not this script (or changed by something else); 1 = original; 2 = the order is kept; 3 = we are also asked to sort
static int state(u64 base) {
    u8 p[LEN]; if (!peek(base + AT, p, LEN)) return 0;
    u64 h = fnv(p, LEN); return h == WHOLE ? 1 : h == KEPT ? 2 : h == SORTED ? 3 : 0;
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
static bool put_sorting(u64 base) {  // from state 2: nothing runs ASK until the jump to it is written, in one go
    __try {
        u64 a = base + AT + HOP_AT; volatile LONG64* q = (volatile LONG64*)(a & ~15ULL); unsigned k = (unsigned)(a & 15); if (k > 10) return false;
        memcpy((void*)(base + AT + ASK_AT), ASK, sizeof ASK); MemoryBarrier();
        alignas(16) LONG64 old[2] = {q[0], q[1]}, neu[2] = {old[0], old[1]}; memcpy((u8*)neu + k, HOP, sizeof HOP);
        if (!InterlockedCompareExchange128(q, neu[1], neu[0], old)) return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return state(base) == 3;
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
    for (unsigned turn = 0;; Sleep(500)) {
        if (++turn % 2) safe_look();
        DWORD now = GetTickCount(); int st = at ? state(at) : 0;
        if (at && st != last) { last = st; since = now; failed = false; if (!st) say("the script is gone, or something else changed it: looking again"); }
        if (st == 1 && !failed && now - since >= 5000) {
            if (put(at)) { last = 2; since = now; say("script changed at %p, checked OK: outfits keep their place", (void*)at); }
            else { failed = true; say("could not change the script at %p", (void*)at); }
        } else if (st == 2 && !failed && g_hooked) {
            if (put_sorting(at)) { last = 3; since = now; say("sorting: script changed, checked OK"); }
            else { failed = true; say("sorting: could not change the script at %p, outfits keep the order of the trunk", (void*)at); }
        }
        // the game can load another copy while the old one stays in memory: look again once a minute
        if (st != 1 && now - looked >= (st >= 2 ? 60000u : now - since < 300000 ? 5000u : 30000u)) {
            int n; u64 b = search(at, &n); looked = GetTickCount();
            if (n == 1) { at = b; last = 1; since = GetTickCount(); failed = false; say("script found at %p, changing it in 5 s", (void*)at); }
            else if (n > 1) say("%d copies of the script: waiting", n);
        }
        if (!at && !told && now - t0 > 180000) { told = true; say("script not found after 3 minutes (no game loaded yet, or another game version)"); }
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h); GetModuleFileNameA(h, g_dir, MAX_PATH);
        char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0;
        s = strstr(g_dir, "\\.vise-hot\\"); if (s) s[1] = 0;  // VISE's plugin watch loads a copy from there
        HMODULE self; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, g_dir, &self);  // the game can still be in our hook: never unloaded
        snprintf(g_log, sizeof g_log, "%soutfit_order.log", g_dir);
        remove(g_log); say("Loadout Order 0.5.2 loaded");
        load_history(); settings();
        if (HANDLE t = CreateThread(0, 0, worker, 0, 0, 0)) CloseHandle(t);
    }
    return TRUE;
}

// VISE calls this right after loading the plugin. Never refuses: without what sorting needs, the outfits still keep their place.
VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    if (!host || !info) return VISE_ERR_INVALID_ARG;
    *info = {sizeof *info, host->abi_major, (uint16_t)std::min<int>(host->abi_minor, VISE_ABI_MINOR), view("Loadout Order"), view("0.5.2"), view("JGtm")};
    start_sorting(host);
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*) { stop_sorting(); }
