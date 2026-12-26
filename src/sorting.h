// Everything around the sorting: the hook the script calls, the click of the right stick, settings, names, history, message on screen.
#pragma once
#include <xinput.h>
#include "vise.h"
#include "wheel.h"

static const u64 R_NATIVE = 0x3C0B9E0;  // the native that returns 32: handler(call), call = {arguments, results, number of arguments}
static const u8 S_NATIVE[13] = {0x56,0x57,0x48,0x83,0xEC,0x28,0x83,0x79,0x10,0x00,0x48,0x89,0xCE};
static const u64 N_LABEL = 0x5649534554584C47ULL, N_LANGUAGE = 0x397CA033246E825AULL, N_CHARACTER = 0x6BB683FC651CCE47ULL;  // VISE::_GET_TEXT_LABEL, GET_CURRENT_LANGUAGE, the character being played
static const u64 N_SLOT = 0xD8FB6FBC27A4DA76ULL, N_SLOT_NUMBER = 0x0ACC0AA2A49B0ABFULL;  // (character, slot of the wardrobe): label of its name; number, shown + 1 when not 0
static const u32 HOST_NEEDS = offsetof(vise_host_api_v1, unregister_hook) + sizeof(void*), DRAW_NEEDS = offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*);
struct Call { u64* args; u64* results; int count; };
typedef void (*Native)(Call*);

static const vise_host_api_v1* volatile g_host = 0;
static Native g_native = 0; static volatile LONG g_hooked = 0;
static vise_handle_t g_tick = {0, 0}, g_hud = {0, 0}, g_hook = {0, 0};
static SRWLOCK g_lock = SRWLOCK_INIT;  // everything below: read and changed by the script's thread and VISE's tick
struct Lock { Lock() { AcquireSRWLockExclusive(&g_lock); } ~Lock() { ReleaseSRWLockExclusive(&g_lock); } };

struct Choice { Sort sort; bool reverse; };
static Choice g_choice[3]; static bool g_stick = true;  // Jason's, Lucia's, and the order of the trunk until the game says who is played
static Layout g_layout; static bool g_known = false;
static Wheel g_wheel = {}; static bool g_has_wheel = false, g_again = false;  // again: sort the open wheel at the next tick
static std::vector<u32> g_trunk;                      // keys, in the order of the trunk
static std::map<u32, std::string> g_names;            // label -> text ("" once looked for and not found)
static std::vector<u32> g_ask;                        // labels to look for
struct Slot { u32 who, slot, key; }; struct SlotName { u32 label; int number; };
static std::map<u64, SlotName> g_slots; static std::vector<Slot> g_slot_ask;  // names of the saved outfits, by character and slot; looked for each time the wheel opens: the player can rename them
static std::map<u32, History> g_past; static std::map<u32, u32> g_last_worn; static u32 g_clock = 0, g_who = 0; static bool g_save = false;
static const char* const WHO[2] = {"jason", "lucia"};
static int who() { return g_who == 0x072B3FF4 ? 0 : g_who == 0xD058819F ? 1 : 2; }

static vise_str_view_t view(const char* s) { return {s, strlen(s)}; }
static bool native(u64 id, std::initializer_list<u64> a, u64* out) {  // game thread
    const vise_host_api_v1* h = g_host; if (!h) return false;
    vise_native_ctx_v1 c = {}; c.size = sizeof c; for (u64 v : a) c.args[c.arg_count++] = v;
    if (h->invoke_native(h->ctx, id, &c) != VISE_OK || !c.return_count) return false;
    *out = c.returns[0]; return true;
}
static u32 joaat(const char* s) { u32 h = 0; for (; *s; s++) { h += (u8)*s; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }

// ---- files ----
static std::string path(const char* name) { return std::string(g_dir) + name; }
static std::string read_file(const std::string& p) {
    std::string r; if (FILE* f = fopen(p.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0 && r.size() < 1 << 20) r.append(b, n); fclose(f); } return r;
}
static bool write_file(const std::string& p, const std::string& t) {  // never leaves half a file
    std::string tmp = p + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false;
    bool ok = fwrite(t.data(), 1, t.size(), f) == t.size(); ok = fclose(f) == 0 && ok;
    if (ok && MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileA(tmp.c_str()); return false;
}
static u64 stamp(const std::string& p) { WIN32_FILE_ATTRIBUTE_DATA d; return GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &d) ? (u64)d.ftLastWriteTime.dwHighDateTime << 32 | d.ftLastWriteTime.dwLowDateTime : 0; }

static const char* const WORDS[SORTS] = {"trunk", "name", "added", "worn"};
static const char INI[] = "OutfitOrder.ini"; static u64 g_ini = 0;
static bool line_value(const std::string& line, std::string* key, std::string* value) {
    size_t c = line.find_first_of(";#"), e = line.find('='); if (e == std::string::npos || e > c) return false;
    auto trim = [](std::string s) { size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); s = a == std::string::npos ? "" : s.substr(a, b - a + 1); for (char& x : s) if (x >= 'A' && x <= 'Z') x += 32; return s; };
    *key = trim(line.substr(0, e)); *value = trim(line.substr(e + 1, c == std::string::npos ? c : c - e - 1)); return true;
}
template <class F> static void each_line(const std::string& t, F f) { for (size_t a = 0; a < t.size();) { size_t b = t.find('\n', a); if (b == std::string::npos) b = t.size(); f(t.substr(a, b - a)); a = b + 1; } }
static void settings() {  // at start, then when the file changes (the native settings menu writes it)
    std::string p = path(INI); u64 s = stamp(p);
    if (!s) {
        if (g_ini) return;  // being replaced, or removed: the last values stay
        write_file(p, "# Outfit Order. Changes apply within two seconds. Jason and Lucia each have their own order.\r\n"
                      "# sort: trunk (the order of the trunk), name, added (when it was put in the trunk), worn (last worn first)\r\nsort_jason=trunk\r\nsort_lucia=trunk\r\n"
                      "# reverse: 1 turns the order around\r\nreverse_jason=0\r\nreverse_lucia=0\r\n"
                      "# stick: 1 = clicking the right stick on the wheel goes to the next sort, for the character being played\r\nstick=1\r\n");
        g_ini = stamp(p); return;
    }
    if (s == g_ini) return;
    g_ini = s; Choice was = g_choice[who()];
    each_line(read_file(p), [](const std::string& l) {
        std::string k, v; if (!line_value(l, &k, &v)) return;
        for (int w = 0; w < 2; w++) {
            if (k == std::string("sort_") + WHO[w]) { for (int i = 0; i < SORTS; i++) if (v == WORDS[i]) g_choice[w].sort = (Sort)i; }
            if (k == std::string("reverse_") + WHO[w] && (v == "0" || v == "1")) g_choice[w].reverse = v == "1";
        }
        if (k == "stick" && (v == "0" || v == "1")) g_stick = v == "1";
    });
    if (was.sort != g_choice[who()].sort || was.reverse != g_choice[who()].reverse) g_again = true;
    for (int w = 0; w < 2; w++) say("settings: %s sort=%s reverse=%d", WHO[w], WORDS[g_choice[w].sort], g_choice[w].reverse);
    if (!g_stick) say("settings: right stick off");
}
static void save_sort() {  // only the line of the character being played changes
    const std::string name = std::string("sort_") + WHO[who()], now = name + "=" + WORDS[g_choice[who()].sort];
    std::string p = path(INI), t = read_file(p), r; bool done = false; if (t.empty() && stamp(p)) { say("settings: could not read OutfitOrder.ini, sort not saved"); return; }
    each_line(t, [&](std::string l) { std::string k, v; if (line_value(l, &k, &v) && k == name) { if (done) return; done = true; l = now + (l.back() == '\r' ? "\r" : ""); } r += l + "\n"; });
    if (!done) r += now + "\r\n";
    if (write_file(p, r)) g_ini = stamp(p); else say("settings: could not write OutfitOrder.ini");
}
static const char PAST[] = "outfit_order_history.txt";
static bool g_keep = false;  // the file is there but could not be read: never replace it
static void load_history() {
    if (stamp(path(PAST)) && read_file(path(PAST)).empty()) { g_keep = true; say("could not read %s: it will not be changed until the next start", PAST); return; }
    each_line(read_file(path(PAST)), [](const std::string& l) {
        u32 who, key, added, worn, gone; if (sscanf(l.c_str(), "%8x %8x %u %u %u", &who, &key, &added, &worn, &gone) != 5) return;
        g_past[who][key] = {added, worn, gone != 0}; g_clock = std::max(g_clock, std::max(added, worn));
    });
    for (auto& w : g_past) { u32 best = 0; for (auto& p : w.second) if (p.second.worn > best) { best = p.second.worn; g_last_worn[w.first] = p.first; } }
}
static void save_history() {
    if (g_keep) return;
    std::string t = "# Outfit Order: when each outfit was added and last worn. Character, outfit, added, worn (higher = more recent), taken out. Delete this file to start again.\r\n"; char b[96];
    for (auto& w : g_past) for (auto& p : w.second) { snprintf(b, sizeof b, "%08X %08X %u %u %d\r\n", w.first, p.first, p.second.added, p.second.worn, p.second.gone); t += b; }
    if (!write_file(path(PAST), t)) say("could not write %s", PAST);
}
// Names typed with More Saved Outfits and Rename: the game only knows their number, the text is in that mod's file.
static void typed_names() {
    static u64 last = 0; std::string p = path("saved_outfits_names.txt"); u64 s = stamp(p); if (!s || s == last) return; last = s;
    each_line(read_file(p), [](const std::string& l) { u32 k; int at = 0; if (sscanf(l.c_str(), "%8x=%n", &k, &at) == 1 && at && (k >> 16) == 0x5AFC) { std::string n = l.substr(at); while (!n.empty() && n.back() == '\r') n.pop_back(); g_names[k] = n; } });
    g_again = true;
}

// ---- sorting ----
static void need_name(u32 k) { if (k && !g_names.count(k) && std::find(g_ask.begin(), g_ask.end(), k) == g_ask.end()) g_ask.push_back(k); }
static void name_slots(std::vector<Outfit>& v) { for (Outfit& o : v) if (o.slot) { auto s = g_slots.find((u64)g_who << 32 | o.slot); if (s != g_slots.end()) { o.label = s->second.label; o.number = s->second.number; } } }
static void need_names(const std::vector<Outfit>& v) { for (const Outfit& o : v) { need_name(o.label); if (o.slot) g_slot_ask.push_back({g_who, o.slot, o.key}); else need_name(o.key); } }
static void ask_slots() {  // game thread
    static const u32 FIXED[4][2] = {{0x1D58649E, 0xB8A5D2B2}, {0x687CB981, 0xB8A5D2B2}, {0x41E5E6B6, 0x7EA06CD0}, {0x44A72B72, 0xA09CDC81}};  // scuba gear (two), gymwear, swimwear: the script names them itself
    for (const Slot& s : g_slot_ask) {
        SlotName n = {0, 0}; u64 r = 0; for (auto& f : FIXED) if (f[0] == s.slot) n.label = f[1];
        if (!n.label) {
            if (!native(N_SLOT, {s.who, s.slot}, &r)) { static bool told = false; if (!told) { told = true; say("sorting: the names of the saved outfits cannot be read"); } }
            else if (r) { n.label = (u32)r; if (native(N_SLOT_NUMBER, {s.who, s.slot}, &r) && (int)r > 0 && (int)r < 1000) n.number = (int)r + 1; }
        }
        if (!n.label) n.label = s.key;
        need_name(n.label); SlotName& was = g_slots[(u64)s.who << 32 | s.slot];
        if (was.label != n.label || was.number != n.number) { was = n; g_again = true; static int told = 0; if (told++ < 40) say("slot %08X of %08X: label %08X number %d", s.slot, s.who, n.label, n.number); }
    }
    g_slot_ask.clear();
}
static void dump(const char* what, u64 a) { u64 q[8]; if (peek(a, q, sizeof q)) say("  %s %llX: %llX %llX %llX %llX %llX %llX %llX %llX", what, a, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7]); else say("  %s %llX: not readable", what, a); }
// Tells what is in the list, item by item, once for each different list. True if it was told.
static bool describe(const List& li, int sel) {
    static std::vector<u64> seen; const Choice& c = g_choice[who()]; std::vector<Outfit> v; std::vector<std::string> lines; char b[256];
    u64 id = 0xcbf29ce484222325ULL; auto mix = [&](u64 x) { id = (id ^ x) * 0x100000001b3ULL; }; mix(g_who); mix(c.sort * 2 + c.reverse); mix(li.count); mix(sel);
    for (int i = 0; i < li.count; i++) {
        Fields f; u64 q[7] = {}; const char* mark = i == sel ? " (selected)" : "";
        if (!get(li.all[i] + g_layout.object, &f)) { snprintf(b, sizeof b, "  %d: not readable", i); mix(1); }
        else if (like_outfit(f)) {
            std::vector<Outfit> one = {{li.all[i], f.key, f.label, i, 0, 0}}; bool twice = false; for (const Outfit& o : v) twice |= o.key == f.key;
            snprintf(b, sizeof b, "  %d: outfit %08X label %08X \"%.100s\"%s%s", i, f.key, f.label, name_of(one[0], g_names).c_str(), twice ? " (same as another)" : "", mark);
            v.push_back(one[0]); mix(f.key);
        } else if (like_saved(f)) {
            Saved s = as_saved(f); std::vector<Outfit> one = {{li.all[i], s.key, 0, i, s.slot, 0}}; name_slots(one); bool twice = false; for (const Outfit& o : v) twice |= o.key == s.key;
            snprintf(b, sizeof b, "  %d: saved outfit %08X slot %08X \"%.100s\"%s%s", i, s.key, s.slot, name_of(one[0], g_names).c_str(), twice ? " (same as another)" : "", mark);
            v.push_back(one[0]); mix(s.key);
        } else {
            memcpy(q, &f, sizeof f);
            if (q[0] == 0x765D2DBE) { snprintf(b, sizeof b, "  %d: clothes worn, not saved%s", i, mark); mix(3); }
            else { snprintf(b, sizeof b, "  %d: something else: %llX %llX %llX %llX %llX %llX%s", i, q[0], q[1], q[2], q[3], q[4], q[5], mark); mix(2); }
        }
        lines.push_back(b);
    }
    need_names(v);
    if (seen.size() >= 40 || std::find(seen.begin(), seen.end(), id) != seen.end()) return false;
    seen.push_back(id); say("sorting: %d items, %d like outfits, character %08X (%s), sort=%s reverse=%d", li.count, (int)v.size(), g_who, who() < 2 ? WHO[who()] : "unknown", WORDS[c.sort], c.reverse);
    for (const std::string& l : lines) say("%s", l.c_str());
    return true;
}
static void on_list(u64 list, u64 selected) {  // the script has just listed the trunk
    static int failed = 0; static bool first = true; int sel; List li; Fields owner;
    if (!get(selected, &sel)) { if (failed++ < 3) say("sorting: selection at %llX not readable", selected); return; }
    if (!g_known) {
        if (!find_layout(list, &g_layout)) { if (failed++ < 5) { say("sorting: list not recognised (fewer than two outfits, or not as expected)"); dump("list", list); u64 p; for (int o = 0; o <= 24; o += 8) if (get(list + o, &p) && p > 0xFFFF) dump("->", p); } return; }
        g_known = true; say("sorting: list recognised (fields at +%d, items at +%d)", g_layout.object, g_layout.array);
    }
    if (!read_list(list, g_layout, &li)) return;
    const bool tell = describe(li, sel);
    std::vector<Outfit> v = outfits(li, g_layout, &owner); name_slots(v);
    if (v.empty()) { if (tell) say("sorting: fewer than two different outfits: nothing to sort"); return; }
    u32 worn = 0; g_trunk.clear(); for (const Outfit& o : v) { g_trunk.push_back(o.key); if (o.place == sel) worn = o.key; }
    if (g_who) g_save |= note(g_past[g_who], &g_clock, g_trunk, worn, &g_last_worn[g_who]);
    order(v, g_choice[who()].sort, g_choice[who()].reverse, g_trunk, g_names, g_past[g_who]);
    int now = sel; if (place(li, v, &now) && now != sel) *(volatile int*)selected = now;
    if (tell) { std::string s; char b[16]; for (const Outfit& o : v) { snprintf(b, sizeof b, " %d", o.place); s += b; } say("sorting: outfits now in this order (numbers above):%.300s", s.c_str()); }
    bool had = g_has_wheel; g_has_wheel = find_wheel(selected, g_layout, owner, &g_wheel);
    if (g_has_wheel != had || first) say(g_has_wheel ? "sorting: wheel found, the right stick can change the order" : "sorting: wheel not found, the right stick does nothing");
    first = false;
}
static bool wheel_open() {
    u8 open; Wheel w; if (!g_has_wheel) return false;
    if (!read_wheel(g_wheel.at, g_layout, g_wheel.owner, &w)) { g_has_wheel = false; return false; }
    g_wheel = w; return get(w.at + g_layout.object + 0x18, &open) && open == 1;
}
static bool sort_open_wheel() {
    List li; int sel; u64 at = g_wheel.slot + g_layout.object + 8; if (!read_list(g_wheel.list, g_layout, &li) || !get(at, &sel)) return false;
    std::vector<Outfit> v = outfits(li, g_layout, 0); if (v.empty()) return false; name_slots(v);
    order(v, g_choice[who()].sort, g_choice[who()].reverse, g_trunk, g_names, g_past[g_who]);
    int now = sel; if (place(li, v, &now) && now != sel) *(volatile int*)at = now;
    return true;
}
static void safe_list(u64 list, u64 selected) { __try { on_list(list, selected); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; if (n++ < 5) say("sorting: error in the list"); } }
static void locked_list(u64 list, u64 selected) { Lock l; safe_list(list, selected); }
static void my_native(Call* c) {  // the game calls it without arguments: only our call has two
    if (c && c->count == 2 && c->args) locked_list(c->args[0], c->args[1]);
    g_native(c);
}

// ---- message on screen ----
static volatile LONG g_shown = -1, g_french = 0; static volatile LONG64 g_until = 0;  // shown: the character, the sort and reverse in one number
static void show() { const Choice& c = g_choice[who()]; InterlockedExchange(&g_shown, who() * SORTS * 2 + c.sort * 2 + c.reverse); InterlockedExchange64(&g_until, (LONG64)GetTickCount64() + 1800); }
static void VISE_CALL on_hud(void*, const vise_draw_api_v1* d) {
    LONG s = g_shown; if (s < 0 || (LONG64)GetTickCount64() > g_until || !d || d->size < DRAW_NEEDS || d->viewport_height < 1) return;
    static const char* const T[2][SORTS] = {{"Trunk order", "Alphabetical", "Date added", "Last worn"}, {"Ordre du coffre", "Alphab\xC3\xA9tique", "Date d'ajout", "Derni\xC3\xA8re port\xC3\xA9" "e"}};
    std::string t = std::string(s / (SORTS * 2) ? "Lucia" : "Jason") + (g_french ? " : " : ": ") + T[g_french ? 1 : 0][s / 2 % SORTS] + (s % 2 ? g_french ? " (invers\xC3\xA9)" : " (reversed)" : "");
    float size = d->viewport_height * 0.026f, w = 0, h = 0, x = d->viewport_width / 2, y = d->viewport_height * 0.06f;
    vise_str_view_t v = {t.data(), t.size()}; d->measure_text_px(d->ctx, v, size, VISE_TEXT_WEIGHT_SEMIBOLD, &w, &h);
    d->draw_rect(d->ctx, x - w / 2 - size * 0.7f, y - size * 0.4f, w + size * 1.4f, h + size * 0.8f, 0, 0, 0, 0.65f, size * 0.25f);
    d->draw_text_px(d->ctx, x, y, v, size, VISE_TEXT_WEIGHT_SEMIBOLD, 1, 1, 1, 1, VISE_TEXT_ALIGN_CENTER);
}

// ---- every frame ----
static bool stick_down() {
    typedef DWORD(WINAPI * Get)(DWORD, XINPUT_STATE*); static Get get = 0; static bool looked = false; static int pad = -1; static ULONGLONG next = 0;
    if (!looked) { looked = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (m) get = (Get)GetProcAddress(m, "XInputGetState"); }
    if (!get) return false;
    XINPUT_STATE s = {}; if (pad >= 0 && get(pad, &s) == 0) return s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB;
    pad = -1; ULONGLONG now = GetTickCount64(); if (now < next) return false; next = now + 1000;  // asking for a pad that is not there is slow
    for (int i = 0; i < 4 && pad < 0; i++) if (get(i, &s) == 0) pad = i;
    return pad >= 0 && (s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB);
}
static void hook_native() {
    static ULONGLONG next = 0; static int tries = 0; ULONGLONG now = GetTickCount64(); if (g_hooked || tries >= 30 || now < next) return; next = now + 1000; tries++;
    const vise_host_api_v1* h = g_host; if (!h) return;
    vise_hook_desc_v1 d = {}; d.size = sizeof d; d.target_rva = R_NATIVE; d.detour = (void*)my_native; d.original = (void**)&g_native; d.expected = S_NATIVE; d.expected_len = sizeof S_NATIVE;
    vise_status_t r = h->register_hook(h->ctx, &d, &g_hook);
    if (r == VISE_OK) { InterlockedExchange(&g_hooked, 1); say("sorting: ready"); }
    else if (r != VISE_ERR_UNAVAILABLE || tries == 30) { tries = 30; say("sorting: off, VISE refused the hook (%s): outfits keep the order of the trunk", vise_status_name(r)); }
}
static void tick() {
    static ULONGLONG slow = 0; static bool down = true; ULONGLONG now = GetTickCount64();
    hook_native();
    u64 played; if (native(N_CHARACTER, {0}, &played)) g_who = (u32)played;  // every time: the outfits of one must never count for the other
    bool open = wheel_open();
    if (now - slow >= 1000) {
        slow = now; u64 v;
        if (native(N_LANGUAGE, {}, &v)) g_french = (u32)v == joaat("fr") || (u32)v == joaat("fr-fr");
        settings(); typed_names();
        if (g_save) { g_save = false; save_history(); }
    }
    ask_slots();
    for (int i = 0; i < 8 && !g_ask.empty(); i++) {
        char t[512] = ""; u64 n = 0; u32 k = g_ask.back(); g_ask.pop_back();
        bool ok = native(N_LABEL, {k, (u64)t, sizeof t}, &n) && n && n < sizeof t; t[sizeof t - 1] = 0; g_names[k] = ok ? t : ""; g_again = true;
        static int told = 0; if (told++ < 40) say("name %08X: \"%s\"", k, g_names[k].c_str());
    }
    if (open && g_stick && who() < 2) {
        bool d = stick_down();
        if (d && !down) {
            settings();  // a change made just now, before the file is written again
            Sort& sort = g_choice[who()].sort; const Sort was = sort; sort = (Sort)((sort + 1) % SORTS);
            if (sort_open_wheel()) { show(); say("right stick: %s sort=%s", WHO[who()], WORDS[sort]); save_sort(); g_again = false; } else sort = was;  // no trunk in this wheel
        }
        down = d;
    } else down = true;  // held before the wheel opened: does not count
    if (g_again && open && sort_open_wheel()) g_again = false;
}
static void safe_tick() { __try { tick(); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; g_has_wheel = false; if (n++ < 5) say("sorting: error in the tick"); } }
static void VISE_CALL on_tick(void*, double) { Lock l; safe_tick(); }

static void start_sorting(const vise_host_api_v1* h) {
    if (h->abi_major != VISE_ABI_MAJOR || h->abi_minor < 8 || h->size < HOST_NEEDS) { say("sorting: off, this VISE is too old (interface %d.%d, 1.8 needed)", h->abi_major, h->abi_minor); return; }
    g_host = h;
    if (h->register_tick(h->ctx, on_tick, 0, &g_tick) != VISE_OK) { say("sorting: off, VISE refused the tick"); g_host = 0; return; }
    if (h->register_hud(h->ctx, on_hud, 0, &g_hud) != VISE_OK) say("no message on screen: VISE refused the drawing");
}
static void stop_sorting() {  // VISE has already removed the hook: the script's call then only gets its 32
    const vise_host_api_v1* h = g_host; if (!h) return;
    if (g_hud.id) h->unregister_hud(h->ctx, g_hud); if (g_tick.id) h->unregister_tick(h->ctx, g_tick);
    Lock l; if (g_save) save_history(); g_save = false; g_has_wheel = false; g_host = 0; InterlockedExchange(&g_hooked, 0);
}
