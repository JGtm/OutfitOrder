// Outside the game: made-up shop menus and saved outfits; checks the order of the Saved Outfits page.
//   essai_garde_robe.exe outfit_order.asi
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "../src/vise.h"
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32; typedef unsigned long long u64;
static int bad = 0; static void check(const char* n, bool ok) { printf("%s : %s\n", ok ? "OK    " : "ECHEC ", n); fflush(stdout); if (!ok) bad++; }
static const u32 ITEMS[10] = {0x08BD7232,0x1B501757,0x698933EC,0x5B4B9771,0x4CD67A87,0x3EAFDE3A,0xB20AC4EE,0xA518AB0A,0x967E0DD5,0x4C28756B};
static const u32 SLOTS[10] = {0xE251A9C6,0xFD375F91,0x880274E1,0x9C0B9D3B,0x9DC7A0B3,0xB8A05664,0xCA6379EA,0xFEFD631D,0x563E915A,0x6D89BEDC};
static const u32 J = 0x072B3FF4, L = 0xD058819F, OTHER = 0x11112222;
static u8* g_base; static vise_tick_fn g_tick; static u32 g_who = J; static bool g_items = true;
static std::map<u64, u32> g_label, g_number; static std::map<u32, std::string> g_text;
static vise_status_t VISE_CALL reg_tick(void*, vise_tick_fn f, void*, vise_handle_t* h) { g_tick = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL reg_hud(void*, vise_hud_fn, void*, vise_handle_t* h) { *h = {2, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
static vise_status_t VISE_CALL reg_hook(void*, const vise_hook_desc_v1*, vise_handle_t*) { return VISE_ERR_UNAVAILABLE; }
static vise_status_t VISE_CALL image(void*, vise_target_image_info_v1* i) { i->base_address = (u64)g_base; return VISE_OK; }
static vise_status_t VISE_CALL invoke(void*, u64 id, vise_native_ctx_v1* c) {
    c->return_count = 1; c->returns[0] = 0;
    if (id == 0x6BB683FC651CCE47ULL) c->returns[0] = g_who;
    if (id == 0x4023EC4D016F5443ULL && g_items) { u32 k = (u32)c->args[0], s = (k >> 16) == 0x5AFD ? 0x5AFE0000 | (k & 0xFFFF) : 0; for (int i = 0; i < 10; i++) if (ITEMS[i] == k) s = SLOTS[i]; if (s) { u32* o = (u32*)c->args[1]; o[0] = k; o[6] = s; c->returns[0] = 1; } }
    if (id == 0xD8FB6FBC27A4DA76ULL) c->returns[0] = g_label[c->args[0] << 32 | (u32)c->args[1]];
    if (id == 0x0ACC0AA2A49B0ABFULL) c->returns[0] = g_number[c->args[0] << 32 | (u32)c->args[1]];
    if (id == 0x5649534554584C47ULL) { std::string t = g_text[(u32)c->args[0]]; strcpy((char*)c->args[1], t.c_str()); c->returns[0] = t.size(); }
    return VISE_OK;
}
struct Head { u64 p; u16 n, cap; u32 pad; }; struct Row { u32 item, a; u64 b, c; };
static u8* mem(size_t n) { return (u8*)VirtualAlloc(0, n, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static u8* node(u32 key, const std::vector<u32>& rows, const std::vector<u8*>& kids) {
    u8* n = mem(0x1000); *(u32*)n = key; Row* r = (Row*)mem(0x1000); for (size_t i = 0; i < rows.size(); i++) r[i] = {rows[i], rows[i] ^ 0x55, rows[i] * 3ull, 7};
    *(Head*)(n + 0x28) = {(u64)r, (u16)rows.size(), (u16)rows.size(), 0}; u64* k = (u64*)mem(0x1000); for (size_t i = 0; i < kids.size(); i++) k[i] = (u64)kids[i];
    *(Head*)(n + 0x18) = {(u64)k, (u16)kids.size(), (u16)kids.size(), 0}; return n;
}
static u8* shop(const std::vector<std::pair<u32, u8*>>& menus) {
    u8 *root = mem(0x1000), *m = mem(0x1000); *(Head*)(root + 0x10) = {(u64)m, (u16)menus.size(), (u16)menus.size(), 0};
    for (size_t i = 0; i < menus.size(); i++) { *(u32*)(m + 40 * i) = menus[i].first; u64* k = (u64*)mem(0x1000); *k = (u64)menus[i].second; *(Head*)(m + 40 * i + 8) = {(u64)k, 1, 1, 0}; } return root;
}
static std::vector<u32> read(u8* n) { Head h = *(Head*)(n + 0x28); std::vector<u32> v; for (int i = 0; i < h.n; i++) { Row& r = ((Row*)h.p)[i]; v.push_back(r.a == (r.item ^ 0x55) && r.b == r.item * 3ull && r.c == 7 ? r.item : 0); } return v; }
static u8* g_store; static void save(int who, u32 slot, const char* name, int number = 0) {  // name 0: takes the outfit out; "": no name
    static u32 label = 1000; const u32 c = who ? L : J; u8* e = g_store + 0x948 * who; u32* t = *(u32**)(e + 0x10); int n = *(u16*)(e + 0x18);
    for (int i = 0; i < n; i++, t += 4) if (t[0] == slot) t[2] = name != 0;
    u32& l = g_label[(u64)c << 32 | slot]; l = 0; if (name && *name) { g_text[++label] = name; l = label; } g_number[(u64)c << 32 | slot] = number;
}
static void ticks(int ms) { for (int i = 0; i < ms / 20; i++) { g_tick(0, 0.02); Sleep(20); } }
static void setting(const std::string& p, const char* t) { FILE* f = fopen(p.c_str(), "wb"); fputs(t, f); fclose(f); }
static u32 E(int i) { return 0x5AFD0000 | (0x100 * (i + 1)); } static u32 ES(int i) { return 0x5AFE0000 | (0x100 * (i + 1)); }

static u8* volatile g_watch; static volatile LONG g_torn, g_reads; static volatile bool g_stop;
static DWORD WINAPI reader(LPVOID) {  // the game: takes the address and the number, then reads the rows at its own pace
    while (!g_stop) { u8* w = g_watch; u16 n = *(volatile u16*)(w + 0x30); Row* p = *(Row* volatile*)(w + 0x28); std::set<u32> all; bool ok = true; for (int i = 0; i < n; i++) { Row r = p[i]; ok &= r.a == (r.item ^ 0x55) && all.insert(r.item).second; } if (!ok) InterlockedIncrement(&g_torn); InterlockedIncrement(&g_reads); } return 0;
}
static u8* volatile g_grow; static DWORD WINAPI adder(LPVOID) {  // another mod making the list longer: address, then number
    for (int k = 0; k < 6; k++) { u8* w = g_grow; Head h = *(Head*)(w + 0x28); Row* r = (Row*)mem(0x1000); memcpy(r, (void*)h.p, h.n * sizeof(Row)); r[h.n] = {E(k), E(k) ^ 0x55, E(k) * 3ull, 7}; *(u64 volatile*)(w + 0x28) = (u64)r; Sleep(k % 2 ? 0 : 3); *(u32 volatile*)(w + 0x30) = (h.n + 1) * 0x10001u; Sleep(450); } return 0;
}

int main(int, char** v) {
    std::string dir = v[1]; dir = dir.substr(0, dir.find_last_of("\\/") + 1); const std::string ini = dir + "OutfitOrder.ini"; DeleteFileA(ini.c_str()); DeleteFileA((dir + "saved_outfits_names.txt").c_str());
    g_base = (u8*)VirtualAlloc(0, 0xAC00000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); if (!g_base) return 99;
    HMODULE m = LoadLibraryA(v[1]); auto init = m ? (vise_plugin_entry_fn)GetProcAddress(m, "vise_plugin_init") : 0; if (!init) { puts("ECHEC  : plugin"); return 98; }
    vise_host_api_v1 h = {}; h.size = sizeof h; h.abi_major = 1; h.abi_minor = 10; h.register_tick = reg_tick; h.unregister_tick = unreg; h.register_hud = reg_hud; h.unregister_hud = unreg; h.register_hook = reg_hook; h.unregister_hook = unreg; h.invoke_native = invoke; h.target_image = image;
    vise_plugin_info_v1 info = {}; check("VISE accepte", init(&h, &info) == VISE_OK && g_tick);
    auto log = [&] { std::string x; FILE* f = fopen((dir + "outfit_order.log").c_str(), "rb"); int c; while (f && (c = fgetc(f)) != EOF) x += (char)c; if (f) fclose(f); return x; }; auto count = [&](const char* w) { std::string x = log(); int k = 0; for (size_t a = 0; (a = x.find(w, a)) != std::string::npos; a++) k++; return k; };
    ticks(2500); check("menus pas encore charges : rien", count("wardrobe:") == 0);

    g_store = mem(0x4000); for (int w = 0; w < 2; w++) { u8* e = g_store + 0x948 * w; *(u32*)e = w ? L : J; u32* t = (u32*)mem(0x2000); *(u64*)(e + 0x10) = (u64)t; *(u16*)(e + 0x18) = 20; for (int i = 0; i < 20; i++) t[4 * i] = i < 10 ? SLOTS[i] : ES(i - 10); }
    *(u64*)(g_base + 0x78ABA10) = (u64)g_store; *(u16*)(g_base + 0x78ABA18) = 2;
    std::vector<u32> ten(ITEMS, ITEMS + 10), twenty = ten; for (int i = 0; i < 10; i++) twenty.push_back(E(i));
    std::vector<u32> odd = ten; odd.insert(odd.begin() + 2, 0x77777777);  // a row that is not an outfit
    std::vector<u32> nine(ITEMS, ITEMS + 9);
    u8 *pj = node(0xC2C6A68B, twenty, {}), *pl = node(0xC2C6A68B, odd, {}), *po = node(0xC2C6A68B, ten, {}), *pn = node(5, nine, {});
    save(0, SLOTS[0], "Zorro"); save(0, SLOTS[1], "tenue 10"); save(0, SLOTS[3], "\xC3\x89t\xC3\xA9"); save(0, SLOTS[5], ""); save(0, SLOTS[7], "Tenue", 1); save(0, ES(2), "cow-boy"); save(0, ES(5), "eau");
    save(1, SLOTS[4], "B"); save(1, SLOTS[9], "A"); save(1, SLOTS[0], "C");
    u8* root = shop({{0x584369CB, node(1, {}, {node(2, {3, 4}, {}), pj, pn})}, {0xD1F7F979, node(1, {}, {pl})}, {OTHER, po}}); g_watch = pj; HANDLE th = CreateThread(0, 0, reader, 0, 0, 0);
    const Head hj = *(Head*)(pj + 0x28); std::vector<u8> first((u8*)hj.p, (u8*)hj.p + 20 * 24);
    g_items = false; *(u64*)(g_base + 0xABB8E50) = (u64)root; ticks(4000); check("emplacements pas connus : rien ne change", read(pj) == twenty && read(pl) == odd);
    g_items = true; ticks(4500);
    // cow-boy, eau, Ete, Tenue 2, tenue 10, Zorro, (sans nom), then the empty ones as the game has them
    std::vector<u32> want = {E(2), E(5), ITEMS[3], ITEMS[7], ITEMS[1], ITEMS[0], ITEMS[5], ITEMS[2], ITEMS[4], ITEMS[6], ITEMS[8], ITEMS[9], E(0), E(1), E(3), E(4), E(6), E(7), E(8), E(9)};
    check("Jason : alphabetique (accents, numeros), sans nom apres, puis les vides dans l'ordre du jeu", read(pj) == want);
    std::vector<u32> wl = {ITEMS[9], ITEMS[4], 0x77777777, ITEMS[0], ITEMS[1], ITEMS[2], ITEMS[3], ITEMS[5], ITEMS[6], ITEMS[7], ITEMS[8]};
    check("Lucia : ses tenues a elle, la ligne inconnue garde sa place", read(pl) == wl); check("autre menu et autre page : inchanges", read(po) == ten && read(pn) == nine);
    check("l'ancienne liste n'a pas bouge", !memcmp(first.data(), (void*)hj.p, first.size())); { Head n = *(Head*)(pj + 0x28); check("le nombre de lignes non plus", n.n == 20 && n.cap == 20 && n.p != hj.p); }
    int w0 = count("by name"); ticks(3000); check("rien a faire : rien d'ecrit", count("by name") == w0 && w0 == 2);
    g_who = L; ticks(2500); check("changer de personnage ne change rien", read(pj) == want && read(pl) == wl);
    save(0, SLOTS[0], "Abeille"); ticks(4500); { auto r = read(pj); check("tenue renommee : reclassee", r[0] == ITEMS[0] && r[1] == E(2)); }
    save(0, SLOTS[2], "Dune"); ticks(4500); { auto r = read(pj); check("nouvelle tenue : a sa place, premier vide ensuite", r[2] == ITEMS[2] && r[8] == ITEMS[4]); }
    save(0, E(2) ^ 0x30000, 0); ticks(4500); { auto r = read(pj); check("tenue supprimee : retourne avec les vides", r[1] == ITEMS[2] && r[13] == E(2)); }
    g_text[5000] = ""; g_label[(u64)J << 32 | SLOTS[1]] = 0x5AFC0001; setting(dir + "saved_outfits_names.txt", "5AFC0001=\xC3\xA0 la plage\r\n"); ticks(4500); check("nom tape avec More Saved Outfits", read(pj)[0] == ITEMS[1] || read(pj)[1] == ITEMS[1]);
    save(0, SLOTS[0], ""); ticks(4500); { auto r = read(pj); check("nommee puis sans nom au meme emplacement : apres les nommees", r[0] == ITEMS[1] && r[5] == ITEMS[0] && r[6] == ITEMS[5]); }
    setting(ini, "sort_jason=trunk\r\nwardrobe=0\r\n"); ticks(4500); check("reglage coupe : ordre du jeu remis", read(pj) == twenty && read(pl) == odd && count("the game's order") >= 2);
    setting(ini, "sort_jason=worn\r\nwardrobe=1\r\n"); ticks(4500); check("reglage remis : trie de nouveau, sans lien avec le tri du coffre", read(pl) == wl && read(pj) != twenty);
    // another mod makes Lucia's list longer meanwhile
    g_watch = pl; Sleep(50); LONG torn = g_torn; g_watch = pj; g_grow = pl; HANDLE a = CreateThread(0, 0, adder, 0, 0, 0); ticks(8000); WaitForSingleObject(a, INFINITE);
    { auto r = read(pl); std::set<u32> s(r.begin(), r.end()); check("autre mod qui allonge la liste : rien de perdu, puis trie", r.size() == 17 && s.size() == 17 && !s.count(0) && r[0] == ITEMS[9] && r[1] == ITEMS[4] && r[2] == 0x77777777 && r[3] == ITEMS[0] && r[16] == E(5)); }
    check("aucune lecture abimee pendant tout l'essai", g_torn == 0 && torn == 0 && g_reads > 100000);
    { u8* p2 = node(1, twenty, {}); u8* r2 = shop({{0x584369CB, p2}}); g_watch = p2; *(u64*)(g_base + 0xABB8E50) = (u64)r2; ticks(8000); check("autre catalogue (ExtendedShops) : trie aussi", read(p2)[0] == read(pj)[0] && read(p2) != twenty);
      g_stop = true; WaitForSingleObject(th, INFINITE); VirtualFree(p2, 0, MEM_RELEASE); ticks(3000); *(u64*)(g_base + 0xABB8E50) = 0x123456789000ULL; ticks(3000); *(u64*)(g_base + 0xABB8E50) = 0; ticks(2000); check("catalogue libere, adresse fausse : aucun plantage", count("error") == 0); }
    printf("%d lectures, %d echec(s)\n", (int)g_reads, bad); return bad;
}
