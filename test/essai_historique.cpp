// The history file is held by another program when the plugin starts: it must not be replaced.  essai_historique.exe outfit_order.asi
#include <windows.h>
#include <cstdio>
#include <string>
#include "../src/vise.h"
typedef unsigned long long u64;
struct Call { u64* args; u64* results; int count; }; typedef void (*Native)(Call*);
static vise_tick_fn g_tick; static Native g_detour;
static void stock(Call* c) { *c->results = 32; }
static vise_status_t VISE_CALL rt(void*, vise_tick_fn f, void*, vise_handle_t* h) { g_tick = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL rh(void*, vise_hud_fn, void*, vise_handle_t* h) { *h = {2, 1}; return VISE_OK; }
static vise_status_t VISE_CALL rk(void*, const vise_hook_desc_v1* d, vise_handle_t* h) { if (d->target_rva != 0x3C0B9E0) return VISE_ERR_UNAVAILABLE; g_detour = (Native)d->detour; *d->original = (void*)stock; *h = {3, 1}; return VISE_OK; }
static vise_status_t VISE_CALL iv(void*, u64, vise_native_ctx_v1* c) { c->return_count = 1; c->returns[0] = 0x072B3FF4; return VISE_OK; }
int main(int, char** v) {
    std::string dir = v[1]; dir = dir.substr(0, dir.find_last_of("\\/") + 1) + "outfit_order_history.txt";
    const char T[] = "072B3FF4 00000009 5 6 0\r\n"; FILE* f = fopen(dir.c_str(), "wb"); fputs(T, f); fclose(f);
    HANDLE held = CreateFileA(dir.c_str(), GENERIC_READ, FILE_SHARE_DELETE | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    auto init = (vise_plugin_entry_fn)GetProcAddress(LoadLibraryA(v[1]), "vise_plugin_init"); CloseHandle(held);
    vise_host_api_v1 h = {}; h.size = sizeof h; h.abi_major = 1; h.abi_minor = 10; h.register_tick = rt; h.register_hud = rh; h.register_hook = rk; h.invoke_native = iv; vise_plugin_info_v1 i = {}; init(&h, &i);
    g_tick(0, 0); u64 q[4] = {1, 1, 1, 1}, *own[3] = {q, q + 1, q + 2}, o[2][8] = {}, arr[4] = {(u64)o[0], (u64)o[1]}, list[2] = {(u64)arr, 2}, sel = 0, r = 0;
    for (int k = 0; k < 2; k++) { o[k][0] = (u64)own[0]; o[k][1] = 100 + k; o[k][2] = (u64)own[1]; o[k][3] = (u64)own[2]; o[k][4] = (u64)q; }
    u64 a[2] = {(u64)list, (u64)&sel}; Call c = {a, &r, 2}; g_detour(&c);
    for (int k = 0; k < 70; k++) { g_tick(0, 0); Sleep(20); }
    char b[200] = ""; f = fopen(dir.c_str(), "rb"); fread(b, 1, 199, f); fclose(f);
    bool ok = !strcmp(b, T); printf("%s : historique illisible au demarrage, laisse intact\n", ok ? "OK    " : "ECHEC "); return !ok;
}
