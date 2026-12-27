// Outside the game: a made-up VISE, pad, wheel and trunk; checks the script changes and the sorting.
//   essai_tri.exe script.bin outfit_order.asi xinput1_4.dll kept.bin sorted.bin
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include "../src/vise.h"
typedef unsigned char u8; typedef unsigned u32; typedef unsigned long long u64;
static int bad = 0; static void check(const char* n, bool ok) { printf("%s : %s\n", ok ? "OK    " : "ECHEC ", n); fflush(stdout); if (!ok) bad++; }
static std::vector<u8> load(const char* p) { FILE* f = fopen(p, "rb"); fseek(f, 0, SEEK_END); std::vector<u8> v(ftell(f)); rewind(f); fread(v.data(), 1, v.size(), f); fclose(f); return v; }

// ---- VISE ----
struct Call { u64* args; u64* results; int count; };
typedef void (*Native)(Call*);
static vise_tick_fn g_tick; static vise_hud_fn g_hud; static Native g_detour; static int g_refuse = 2; static std::string g_drawn; static u32 g_who = 0x072B3FF4; static vise_key_fn g_keyfn; static int g_kb = 0, g_ctrl = 0;
static void stock(Call* c) { *c->results = 32; }
static vise_status_t VISE_CALL reg_tick(void*, vise_tick_fn f, void*, vise_handle_t* h) { g_tick = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL reg_hud(void*, vise_hud_fn f, void*, vise_handle_t* h) { g_hud = f; *h = {2, 1}; return VISE_OK; }
static vise_status_t VISE_CALL reg_key(void*, vise_key_fn f, void*, vise_handle_t* h) { g_keyfn = f; *h = {4, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
static vise_event_fn g_button; static std::string g_told; static int g_tells = 0;
static vise_status_t VISE_CALL subscribe(void*, vise_str_view_t n, vise_event_fn f, void*, vise_handle_t* h) { if (std::string(n.data, n.len) != "outfit_order:button") return VISE_ERR_INVALID_ARG; g_button = f; *h = {5, 1}; return VISE_OK; }
static vise_status_t VISE_CALL emit(void*, vise_str_view_t n, vise_str_view_t p, uint32_t) { if (std::string(n.data, n.len) == "outfit_order:command") { g_told.assign(p.data, p.len); g_tells++; } return VISE_OK; }
static vise_status_t VISE_CALL reg_hook(void*, const vise_hook_desc_v1* d, vise_handle_t* h) {
    if (g_refuse-- > 0) return VISE_ERR_UNAVAILABLE;
    if (d->target_rva != 0x3C0B9E0) return VISE_ERR_INVALID_ARG; g_detour = (Native)d->detour; *d->original = (void*)stock; *h = {3, 1}; return VISE_OK;
}
static vise_status_t VISE_CALL invoke(void*, u64 id, vise_native_ctx_v1* c) {
    c->return_count = 1; c->returns[0] = 0;
    if (id == 0x6BB683FC651CCE47ULL) c->returns[0] = g_who;
    if (id == 0xD81D48E75A8E2B98ULL) c->returns[0] = g_kb;
    if (id == 0x6A8DA5B50C5DE432ULL) c->returns[0] = g_ctrl && c->arg_count == 2 && ((u32)c->args[1] == 0x89EA3FA5 || (u32)c->args[1] == 0xD04E9FE2);
    if (id == 0xD8FB6FBC27A4DA76ULL && c->arg_count == 2) { u32 s = (u32)c->args[1]; c->returns[0] = c->args[0] != g_who ? 0 : s == 0xFD375F91 ? 103 : s == 0xFEFD631D ? 102 : s == 0x9DC7A0B3 || s == 0xE251A9C6 ? 105 : 0; }  // tenue 2, Ete, Tenue
    if (id == 0x0ACC0AA2A49B0ABFULL && c->arg_count == 2) c->returns[0] = (u32)c->args[1] == 0x9DC7A0B3 ? 9 : (u32)c->args[1] == 0xE251A9C6 ? 2 : 0;
    if (id == 0x5649534554584C47ULL) { const char* t = c->args[0] == 101 ? "Tenue 10" : c->args[0] == 102 ? "\xC3\x89t\xC3\xA9" : c->args[0] == 103 ? "tenue 2" : c->args[0] == 104 ? "Zorro" : c->args[0] == 105 ? "Tenue" : c->args[0] == 0xB8A5D2B2 ? "Plongee" : ""; strcpy((char*)c->args[1], t); c->returns[0] = strlen(t); }
    return VISE_OK;
}
static void VISE_CALL dr(void*, float, float, float, float, float, float, float, float, float) {}
static void VISE_CALL dt(void*, float, float, vise_str_view_t t, float, int32_t, float r, float g, float b, float, int32_t) { if (r + g + b == 0) return; if (!g_drawn.empty()) g_drawn += "|"; g_drawn.append(t.data, t.len); }
static int g_made, g_sent, g_gone; static float g_box[4]; static u32 g_cw, g_ch; static std::vector<u8> g_pixels;
static uint32_t VISE_CALL cc(void*, uint32_t w, uint32_t h) { g_cw = w; g_ch = h; return ++g_made; }
static int32_t VISE_CALL cu(void*, uint32_t, const uint8_t* p, size_t n, uint32_t stride) { g_sent++; if (n != (size_t)g_cw * g_ch * 4 || stride != g_cw * 4) return 0; g_pixels.assign(p, p + n); return 1; }
static int32_t VISE_CALL cd(void*, uint32_t id, float x, float y, float w, float h, float, float, float, float) { if ((int)id != g_made) return 0; g_box[0] = x; g_box[1] = y; g_box[2] = w; g_box[3] = h; g_drawn = "picture"; return 1; }
static void VISE_CALL cx(void*, uint32_t) { g_gone++; }
static void VISE_CALL mt(void*, vise_str_view_t, float, int32_t, float* w, float* h) { *w = 100; *h = 20; }

// ---- the script's objects ----
static int O, A;  // where the fields and the array items start
struct Obj { u8 b[512]; }; static std::vector<Obj*> g_all;
static u8* obj() { Obj* o = (Obj*)_aligned_malloc(sizeof(Obj), 16); memset(o, 0, sizeof *o); if (O) *(u64*)o->b = 0x140000000ULL + 8; g_all.push_back(o); return o->b; }
template <class T> static T& at(u8* o, int f) { return *(T*)(o + O + f); }
static u8* list(const std::vector<u8*>& v) { u8* l = obj(); u8* a = (u8*)_aligned_malloc(A + 8 * 40, 16); memset(a, 0, A + 320); if (A) *(u64*)a = 0x140000100ULL; if (A > 8) *(int*)(a + 8) = 40; for (size_t i = 0; i < v.size(); i++) ((u64*)(a + A))[i] = (u64)v[i]; at<u64>(l, 0) = (u64)a; at<int>(l, 8) = (int)v.size(); return l; }
static u8 *g_q0, *g_q10, *g_q18, *g_src, *g_wheel, *g_slot, *g_root; static u64 g_stack[300]; static u8* g_mine;
static u8* outfit(u32 key, u32 label) { u8* o = obj(); at<u64>(o, 0) = (u64)g_q0; at<u32>(o, 8) = key; at<u64>(o, 0x10) = (u64)g_q10; at<u64>(o, 0x18) = (u64)g_q18; at<u64>(o, 0x20) = (u64)obj(); at<u32>(o, 0x28) = label; return o; }
static u8* saved(u32 slot, u32 key) { u8* o = obj(); at<u32>(o, 0) = slot; at<u32>(o, 4) = key; at<int>(o, 0x18) = -1; at<u64>(o, 8) = (u64)g_q0; at<u64>(o, 0x10) = (u64)g_q10; return o; }
static u8* unsaved() { return saved(0x765D2DBE, 0); }  // the clothes worn, not saved
static u8* story() { u8* o = obj(); at<int>(o, 4) = 7; at<int>(o, 0x10) = 3; return o; }
static std::vector<u8*> items(u8* l) { u64 a = at<u64>(l, 0); std::vector<u8*> v; for (int i = 0; i < at<int>(l, 8); i++) v.push_back(((u8**)(a + A))[i]); return v; }
static std::string keys(u8* l) { std::string s; for (u8* o : items(l)) s += at<u64>(o, 0) == (u64)g_q0 ? std::to_string(at<u32>(o, 8)) + " " : at<u32>(o, 0) == 0x765D2DBE ? "g " : at<u32>(o, 4) > 7 ? "s" + std::to_string(at<u32>(o, 4)) + " " : "h "; return s; }
static void world() {
    g_q0 = obj(); g_q10 = obj(); g_q18 = obj(); g_src = obj(); at<u64>(g_src, 0x18) = (u64)g_q0; at<u64>(g_src, 0x10) = (u64)g_q10; at<u64>(g_src, 8) = (u64)g_q18;
    std::vector<u8*> slots; for (int i = 0; i < 8; i++) { u8* s = obj(); at<u64>(s, 0) = (u64)list({}); slots.push_back(s); } g_slot = slots[3];
    u8* cats = obj(); at<int>(cats, 0) = 8; at<u64>(cats, 8) = (u64)list(slots);
    g_wheel = obj(); at<u64>(g_wheel, 0x38) = (u64)g_src; at<u64>(g_wheel, 0x58) = (u64)cats; at<u8>(g_wheel, 0x18) = 1; g_root = obj(); at<int>(g_root, 0xF4) = 3; at<u64>(g_wheel, 0) = (u64)g_root; g_stack[20] = (u64)g_wheel;
}
static int g_sel; static u8* g_far;  // far: a stack without the wheel near
static std::string opens(const std::vector<u8*>& v, int worn) {  // what the script does when the wheel opens
    u8* l = list(v); int* s = (int*)(g_far ? g_far : (u8*)&g_stack[200]); *s = worn; u64 r = 0, a[2] = {(u64)l, (u64)s}; Call c = {a, &r, 2}; g_detour(&c);
    if (r != 32) check("la native rend toujours 32", false);
    at<u64>(g_slot, 0) = (u64)list(items(l)); at<int>(g_slot, 8) = g_sel = *s; return keys(l);
}
static void ticks(int ms) { for (int i = 0; i < ms / 20; i++) { g_tick(0, 0.02); Sleep(20); } }
static void ini(const std::string& d, const char* t) { FILE* f = fopen((d + "OutfitOrder.ini").c_str(), "wb"); fputs(t, f); fclose(f); ticks(1300); }
static std::string wheel() { return keys((u8*)at<u64>(g_slot, 0)); }
static u32 selected() { return at<u32>(items((u8*)at<u64>(g_slot, 0))[at<int>(g_slot, 8)], 8); }

int main(int c, char** v) {
    O = c > 6 ? atoi(v[6]) : 8; A = c > 7 ? atoi(v[7]) : 16;
    std::vector<u8> o = load(v[1]), kept = load(v[4]), sorted = load(v[5]); const size_t F = 0x180 + 0x22E92F;
    u8* r = (u8*)VirtualAlloc(0, o.size() + 0x100000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); u8* b = (u8*)(((size_t)r + 0xFFFFF) & ~(size_t)0xFFFFF); memcpy(b, o.data(), o.size());
    HMODULE pad = LoadLibraryA(v[3]); volatile LONG* buttons = (volatile LONG*)GetProcAddress(pad, "g_buttons"); check("fausse manette", buttons != 0);
    std::string dir = v[2]; dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    for (const char* f : {"OutfitOrder.ini", "outfit_order_history.txt"}) DeleteFileA((dir + f).c_str());
    HMODULE m = LoadLibraryA(v[2]); auto init = (vise_plugin_entry_fn)GetProcAddress(m, "vise_plugin_init"); check("plugin charge", m && init); if (!init) return 1;
    vise_host_api_v1 h = {}; h.size = sizeof h; h.abi_major = 1; h.abi_minor = 10; h.register_tick = reg_tick; h.unregister_tick = unreg; h.register_hud = reg_hud; h.unregister_hud = unreg; h.register_key = reg_key; h.unregister_key = unreg; h.subscribe_event = subscribe; h.unsubscribe_event = unreg; h.emit_event = emit; h.register_hook = reg_hook; h.unregister_hook = unreg; h.invoke_native = invoke;
    vise_plugin_info_v1 info = {}; check("VISE accepte", init(&h, &info) == VISE_OK && g_tick && g_hud);
    Sleep(7500); std::vector<u8> want = o; memcpy(&want[F], kept.data(), kept.size());
    check("sans l'accroche : seulement l'ordre garde", !memcmp(b, want.data(), o.size()));
    ticks(3500); check("accroche posee apres deux refus", g_detour != 0); if (!g_detour) return 1;
    Sleep(1200); memcpy(&want[F], sorted.data(), sorted.size()); check("puis le script demande le tri, rien d'autre ne change", !memcmp(b, want.data(), o.size()));
    // The game itself calls the native at 0x133D43: ours must name the same one, or the game crashes when the wheel opens.
    check("l'appel ajoute vise la meme native que le jeu", !memcmp(b + 0x180 + 0x22EB95, b + 0x180 + 0x133D43, 5) && b[0x180 + 0x133D43] == 0xCD);
    { u64 res = 0, junk[2] = {1, 2}; Call k = {junk, &res, 0}; g_detour(&k); check("appel normal du jeu : 32, rien d'autre", res == 32); }

    world(); u8 *a = outfit(1, 101), *e = outfit(2, 102), *t = outfit(3, 103), *z = outfit(4, 104), *n = outfit(5, 0), *g = unsaved(), *s = story(); int* sel = (int*)&g_stack[200];
    auto log = [&] { std::vector<u8> f = load((dir + "outfit_order.log").c_str()); std::string x; for (u8 q : f) if (q != 13) x += (char)q; return x; }; auto count = [&](const char* w) { std::string x = log(); int k = 0; for (size_t p = 0; (p = x.find(w, p)) != std::string::npos; p++) k++; return k; };
    if (O == 8 && A == 40) {  // as in the game: a trunk with only outfits saved in the wardrobe, the first list of the session
        g_who = 0xD058819F; ticks(60);
        u8 *p = saved(0xFD375F91, 71), *q = saved(0xFEFD631D, 72), *w = saved(0x9DC7A0B3, 73), *y = saved(0xE251A9C6, 74), *d = saved(0x1D58649E, 75), *x = unsaved();
        check("tenues enregistrees seules, tri du coffre : ordre inchange", opens({p, q, w, y, d}, 1) == "s71 s72 s73 s74 s75 " && *sel == 1);
        check("journal : tenues enregistrees reconnues", count("saved outfit 00000047 slot FD375F91") == 1 && count("5 items, 5 like outfits") == 1 && count("nothing to sort") == 0 && count("wheel found") == 1);
        ini(dir, "sort_lucia=name\r\nreverse_lucia=0\r\n");
        check("alphabetique : ete, plongee, tenue 2, Tenue 3, Tenue 10", opens({p, q, w, y, d}, 2) == "s72 s75 s71 s74 s73 " && *sel == 4);
        check("journal : noms et numeros", count("\"Tenue 10\"") >= 1 && count("\"Tenue 3\"") >= 1 && count("slot 9DC7A0B3 of D058819F: label 00000069 number 10") == 1);
        { auto click1 = [&] { *buttons = 0x80; ticks(100); *buttons = 0; ticks(60); }; for (int i = 0; i < 3; i++) click1(); check("clic du stick droit : retour au coffre", wheel() == "s71 s72 s73 s74 s75 "); ini(dir, "sort_lucia=name\r\nreverse_lucia=0\r\n"); }
        check("tenue portee pas enregistree : reste en tete", opens({x, w, p, q}, 0) == "g s72 s71 s73 " && *sel == 0 && count("clothes worn, not saved") >= 1);
        opens({a, z, w, p}, 1); ticks(200); check("tenues du jeu et enregistrees ensemble", opens({z, w, a, p}, 1) == "s71 s73 1 4 ");
        ini(dir, "sort_lucia=trunk\r\nreverse_lucia=0\r\n"); opens({p}, 0); check("journal : une seule tenue", count("1 items, 1 like outfits") == 1 && count("nothing to sort") == 1);
        opens({a, outfit(1, 101)}, 0); check("journal : la meme tenue deux fois", count("(same as another)") == 1 && count("nothing to sort") == 2);
        g_who = 0x072B3FF4; ticks(60);
    }
    std::vector<u8*> trunk = {s, a, e, g, t, z, n};
    check("coffre : ordre inchange", opens(trunk, 4) == "h 1 2 g 3 4 5 " && *sel == 4);
    ticks(1300); ini(dir, "# garde ce commentaire\r\nsort_jason=name ; ici\r\nreverse_jason=0\r\nautre=1\r\n");
    check("alphabetique (accents, 2 avant 10, sans nom a la fin)", opens(trunk, 4) == "h 2 3 g 1 4 5 " && *sel == 2);
    check("la roue ouverte garde la tenue choisie", selected() == 3);
    check("journal : l'ordre apres le tri", count("(jason), sort=name reverse=0") == 1 && count("(numbers above): 2 4 1 5 6") == 1 && count("\"tenue 2\" (selected)") >= 1);
    ini(dir, "# garde ce commentaire\r\nsort_jason=name\r\nreverse_jason=1\r\nautre=1\r\n"); check("menu, roue ouverte : inverse", wheel() == "h 4 1 g 3 2 5 " && selected() == 3);
    ini(dir, "# garde ce commentaire\r\nsort_jason=name\r\nreverse_jason=0\r\nautre=1\r\n");
    trunk = {s, a, z, g, t, e, n}; opens(trunk, 1); ini(dir, "# garde ce commentaire\r\nsort_jason=added\r\nreverse_jason=0\r\nautre=1\r\n");
    check("date d'ajout : place dans le coffre sans effet", wheel() == "h 1 2 g 3 4 5 ");
    { std::vector<u8*> less = {s, a, z, g, t, n}; opens(less, 1); std::string back = opens(trunk, 1); check("tenue retiree puis remise : la plus recente", back == "h 1 3 g 4 5 2 "); }
    auto click = [&] { *buttons = 0x80; ticks(100); *buttons = 0; ticks(60); };
    click(); check("clic : derniere portee, la plus recente d'abord", wheel() == "h 1 3 g 4 5 2 " || wheel().substr(0, 6) == "h 1 3 ");
    check("clic : meme tenue choisie", selected() == 1);
    { vise_draw_api_v1 d = {}; d.size = sizeof d; d.viewport_width = 1920; d.viewport_height = 1200; d.draw_rect = dr; d.draw_text_px = dt; d.measure_text_px = mt; auto drawn = [&] { g_drawn.clear(); g_hud(0, &d); return g_drawn; }; auto key = [&](u32 vk, u32 mods) { g_keyfn(0, vk, 1, mods); g_keyfn(0, vk, 0, mods); ticks(60); };
      { vise_draw_api_v1 c = d; c.create_canvas = cc; c.update_canvas = cu; c.draw_canvas = cd; c.destroy_canvas = cx; g_drawn.clear(); g_hud(0, &c); g_hud(0, &c);
        int white = 0, black = 0, clear = 0; for (size_t i = 0; i + 3 < g_pixels.size(); i += 4) { if (g_pixels[i + 3] == 0) clear++; else if (g_pixels[i + 3] == 255) (g_pixels[i] > 250 ? white : g_pixels[i] < 5 ? black : clear)++; }
        check("image de la commande : faite une fois, en bas a droite", g_drawn == "picture" && g_made == 1 && g_sent == 1 && fabsf(g_box[0] + g_box[2] - 1885) < 6 && fabsf(g_box[1] + g_box[3] / 2 - 1116) < 2 && g_box[2] == g_cw && g_box[3] == g_ch);
        check("image : blanc, bord noir, fond transparent", white > 500 && black > 200 && clear > 500);
        c.viewport_height = 1080; g_hud(0, &c); check("autre taille d'ecran : image refaite, l'ancienne rendue", g_made == 2 && g_gone == 1);
        check("le script du stick sait ou dessiner", g_told == "{\"on\":1,\"x\":982,\"y\":930}");
        const float full = g_box[0] + g_box[2]; const std::string r = "{\"ratio\":1.25}"; g_button(0, {}, {r.data(), r.size()}); g_hud(0, &c); size_t ink = 0; const int from = (int)g_cw - 34; for (u32 y = 0; y < g_ch; y++) for (u32 x = from; x < g_cw; x++) ink += g_pixels[((size_t)y * g_cw + x) * 4 + 3];
        check("icone du jeu prete : sa place reste vide, au bord droit", g_made == 3 && ink == 0 && fabsf(g_box[0] + g_box[2] - full) < 2);
        g_kb = 1; ticks(60); check("clavier : le script ne dessine rien", g_told.find("\"on\":0") != std::string::npos); c.viewport_height = 1081; g_hud(0, &c); ink = 0; for (u32 y = 0; y < g_ch; y++) for (u32 x = g_cw - 20; x < g_cw; x++) ink += g_pixels[((size_t)y * g_cw + x) * 4 + 3]; check("clavier : la touche reste dessinee", ink > 0); g_kb = 0; ticks(60); Sleep(3100); ticks(60); g_hud(0, &c); ink = 0; for (u32 y = 0; y < g_ch; y++) for (u32 x = g_cw - 20; x < g_cw; x++) ink += g_pixels[((size_t)y * g_cw + x) * 4 + 3]; check("script arrete : le mod dessine un bouton simple", ink > 0); }
      std::string p = drawn(); check("commande en bas, manette", p == "SORT: LAST WORN|RS" || p == "SORT: LAST WORN|R3");
      g_kb = 1; ticks(60); check("commande en bas, clavier", drawn() == "SORT: LAST WORN|T");
      key('T', VISE_KEY_MOD_REPEAT); key('T', VISE_KEY_MOD_CTRL); key('R', 0); check("touche maintenue, Ctrl+T ou autre touche : rien", drawn() == "SORT: LAST WORN|T");
      key('T', 0); check("touche T : tri suivant", drawn() == "SORT: TRUNK ORDER|T"); for (int i = 0; i < 3; i++) key('T', 0); check("touche T : le tour complet", drawn() == "SORT: LAST WORN|T");
      ticks(2000); check("la commande reste tant qu'on est sur les tenues", drawn() == "SORT: LAST WORN|T");
      at<int>(g_root, 0xF4) = 1; ticks(60); check("autre direction de la roue : pas de commande", drawn() == ""); at<int>(g_root, 0xF4) = 3; ticks(60);
      Sleep(600); check("jeu fige : la commande disparait", drawn() == ""); ticks(60);
      at<u8>(g_wheel, 0x18) = 0; key('T', 0); check("roue fermee : pas de commande", drawn() == ""); at<u8>(g_wheel, 0x18) = 1; ticks(60); check("touche appuyee roue fermee : sans effet ensuite", drawn() == "SORT: LAST WORN|T");
      const char* base = "# garde ce commentaire\r\nsort_jason=worn\r\nreverse_jason=0\r\nautre=1\r\n"; std::string b2 = base;
      ini(dir, (b2 + "key=none\r\n").c_str()); check("touche retiree : pas de commande au clavier", drawn() == ""); ini(dir, (b2 + "key=G\r\nprompt_y=80\r\n").c_str()); check("autre touche", drawn() == "SORT: LAST WORN|G");
      ini(dir, (b2 + "key=t\r\nstick=0\r\n").c_str()); g_kb = 0; ticks(60); check("stick retire : pas de commande a la manette", drawn() == ""); ini(dir, (b2 + "stick=1\r\n").c_str()); ini(dir, base);
      ticks(60); p = drawn(); check("manette : commande dessinee par le mod", p == "SORT: LAST WORN|RS" || p == "SORT: LAST WORN|R3");
      for (int i = 0; i < 4; i++) { click(); if (!i) check("clic : le texte change", drawn().find("SORT: TRUNK ORDER|") == 0); } check("quatre clics : le tour complet", drawn() == p);
      at<int>(g_root, 0xF4) = 1; ticks(1900); check("manette, autre direction : pas de commande", drawn() == ""); at<int>(g_root, 0xF4) = 3; ticks(60); check("retour sur les tenues : commande remise", drawn() == p);
      // the game lists the trunk again while the wheel is open, and the wheel is not on the stack
      g_far = (u8*)VirtualAlloc(0, 0x4000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) + 0x2000; opens(trunk, 1); ticks(60); check("liste refaite, roue ouverte : la commande reste", drawn() == p && count("sorting: listed again, same wheel") == 1);
      click(); check("liste refaite : le clic trie encore", drawn().find("SORT: TRUNK ORDER|") == 0); for (int i = 0; i < 3; i++) click();
      { const int before = count("wheel not found"); u64 src = at<u64>(g_wheel, 0x38); at<u64>(g_wheel, 0x38) = 0; opens(trunk, 1); ticks(60); check("autre roue, introuvable : rien d'affiche, et le journal dit pourquoi", drawn() == "" && count("wheel not found") == before + 1 && count("no longer fits") == 1);
        at<u64>(g_wheel, 0x38) = src; g_far = 0; opens(trunk, 1); ticks(60); check("roue retrouvee a l'ouverture suivante", drawn() == p); }
      ini(dir, base); }
    click(); check("clic : retour au coffre", wheel() == "h 1 4 g 3 2 5 ");
    { std::vector<u8> f = load((dir + "OutfitOrder.ini").c_str()); check("reglage enregistre, le reste du fichier garde", std::string(f.begin(), f.end()) == "# garde ce commentaire\r\nsort_jason=trunk\r\nreverse_jason=0\r\nautre=1\r\n"); }
    { FILE* f = fopen((dir + "OutfitOrder.ini").c_str(), "wb"); fputs("sort_jason=worn\r\nreverse_jason=1\r\n", f); fclose(f); click(); check("reglage change juste avant le clic : pris en compte", wheel() == "h 5 2 g 3 4 1 "); ini(dir, "sort_jason=trunk\r\nreverse_jason=0\r\n"); }
    *buttons = 0x80; ticks(400); *buttons = 0; ticks(60); check("bouton maintenu : un seul changement", wheel() == "h 3 4 g 1 2 5 " || wheel() == "h 2 3 g 1 4 5 ");
    at<u8>(g_wheel, 0x18) = 0; std::string was = wheel(); click(); check("roue fermee : le clic ne fait rien", wheel() == was);
    at<u8>(g_wheel, 0x18) = 1; *(u64*)(g_wheel + O + 0x38) = 0; click(); check("roue remplacee : le clic ne fait rien", wheel() == was);
    { u64 res = 0, args[2] = {0x1234567, 0x10}; Call k = {args, &res, 2}; g_detour(&k); args[1] = (u64)sel; g_detour(&k); args[0] = (u64)obj(); g_detour(&k); check("adresses fausses : aucun plantage", res == 32); }
    { std::vector<u8*> one = {s, a}; check("une seule tenue : inchangee", opens(one, 1) == "h 1 "); std::vector<u8*> many; for (int i = 0; i < 30; i++) many.push_back(outfit(1000 - i, 0)); check("30 tenues", items((opens(many, 0), (u8*)at<u64>(g_slot, 0))).size() == 30); }
    // ---- each character has their own order ----
    { auto open = [&](u32 who) { g_who = who; ticks(60); return opens({z, t, a, e}, 0); }; const u32 J = 0x072B3FF4, L = 0xD058819F;
      *(u64*)(g_wheel + O + 0x38) = (u64)g_src; ini(dir, "sort_jason=name\r\nreverse_jason=0\r\nsort_lucia=trunk\r\nreverse_lucia=0\r\n");
      check("Jason alphabetique, Lucia coffre", open(J) == "2 3 1 4 " && open(L) == "4 3 1 2 ");
      click(); check("clic de Lucia : son tri change", wheel() == "2 3 1 4 "); check("celui de Jason ne bouge pas", open(J) == "2 3 1 4 ");
      open(L); click(); click(); check("Lucia fait le tour, Jason toujours alphabetique", open(J) == "2 3 1 4 ");
      std::vector<u8> f = load((dir + "OutfitOrder.ini").c_str()); check("chacun sa ligne dans le fichier", std::string(f.begin(), f.end()) == "sort_jason=name\r\nreverse_jason=0\r\nsort_lucia=worn\r\nreverse_lucia=0\r\n");
      ini(dir, "sort_jason=trunk\r\nreverse_jason=0\r\nsort_lucia=trunk\r\nreverse_lucia=1\r\n"); check("inverse pour Lucia seulement", open(J) == "4 3 1 2 " && open(L) == "2 1 3 4 ");
      g_who = 0; ticks(60); std::string w = opens({z, t, a, e}, 0); click(); check("personnage inconnu : ordre du coffre, clic sans effet", w == "4 3 1 2 " && wheel() == w); g_who = L; ticks(1200); }
    { std::vector<u8> f = load((dir + "outfit_order_history.txt").c_str()); std::string x(f.begin(), f.end()); check("dates separees dans l'historique", x.find("072B3FF4 00000002") != std::string::npos && x.find("D058819F 00000004") != std::string::npos && x.find("D058819F 00000005") == std::string::npos); }
    memcpy(b, o.data(), o.size()); Sleep(7500); check("script recharge : tout est remis", !memcmp(b, want.data(), o.size()));
    printf("%d echec(s)\n", bad); return bad;
}
