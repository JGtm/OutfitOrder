// Everything around the sorting: the hook the script calls, the right stick and the key, settings, names, history, command on screen.
#pragma once
#include <xinput.h>
#pragma comment(lib, "user32.lib")
#include "vise.h"
#include "wheel.h"
#include "command.h"

static const u64 R_NATIVE = 0x3C0B9E0;  // the native that returns 32: handler(call), call = {arguments, results, number of arguments}
static const u8 S_NATIVE[13] = {0x56,0x57,0x48,0x83,0xEC,0x28,0x83,0x79,0x10,0x00,0x48,0x89,0xCE};
static const u64 N_LABEL = 0x5649534554584C47ULL, N_LANGUAGE = 0x397CA033246E825AULL, N_CHARACTER = 0x6BB683FC651CCE47ULL;  // VISE::_GET_TEXT_LABEL, GET_CURRENT_LANGUAGE, the character being played
static const u64 N_SLOT = 0xD8FB6FBC27A4DA76ULL, N_SLOT_NUMBER = 0x0ACC0AA2A49B0ABFULL;  // (character, slot of the wardrobe): label of its name; number, shown + 1 when not 0
static const u64 N_PRESSED = 0x6A8DA5B50C5DE432ULL, N_KEYBOARD = 0xD81D48E75A8E2B98ULL;  // IS_CONTROL_PRESSED, IS_USING_KEYBOARD_AND_MOUSE
static const u32 HOST_NEEDS = offsetof(vise_host_api_v1, unregister_hook) + sizeof(void*), DRAW_NEEDS = offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*);
struct Call { u64* args; u64* results; int count; };
typedef void (*Native)(Call*);

static const vise_host_api_v1* volatile g_host = 0;
static Native g_native = 0; static volatile LONG g_hooked = 0;
static vise_handle_t g_tick = {0, 0}, g_hud = {0, 0}, g_hook = {0, 0}, g_keys = {0, 0};
static SRWLOCK g_lock = SRWLOCK_INIT;  // everything below: read and changed by the script's thread and VISE's tick
struct Lock { Lock() { AcquireSRWLockExclusive(&g_lock); } ~Lock() { ReleaseSRWLockExclusive(&g_lock); } };

static Sort g_choice[3] = {S_FIXED, S_FIXED, TRUNK}; static bool g_stick = true, g_wardrobe = true, g_prompt = true; static volatile LONG g_key = 'T';  // Jason's, Lucia's, and the order of the trunk until the game says who is played
static Layout g_layout; static bool g_known = false;
static Wheel g_wheel = {}; static bool g_has_wheel = false, g_again = false;  // again: sort the open wheel at the next tick
static std::vector<u32> g_trunk;                      // keys, in the order of the trunk
static std::map<u32, std::string> g_names;            // label -> text ("" once looked for and not found)
static std::vector<u32> g_ask;                        // labels to look for
struct Slot { u32 who, slot, key; }; struct SlotName { u32 label; int number; };
static std::map<u64, SlotName> g_slots, g_shelf; static std::vector<Slot> g_slot_ask;  // names of the saved outfits, by character and slot; looked for each time the wheel opens: the player can rename them. shelf: the same for the page of the wardrobe, where an outfit can be without a name
static std::map<u32, History> g_past; static std::map<u32, u32> g_last_worn; static u32 g_clock = 0, g_who = 0; static bool g_save = false;
enum WeaponSort { W_FIXED, W_GAME, W_NAME, W_USED, WEAPON_SORTS }; static const char* const WEAPON_WORDS[WEAPON_SORTS] = {"fixed", "game", "name", "used"};
struct Weapon { u32 first, used; };                   // counters like those of Past; never forgotten: a weapon put away finds its place again
static std::map<u32, std::map<u32, Weapon>> g_weapons; static WeaponSort g_weapon_sort[2] = {W_FIXED, W_FIXED};  // by character
static std::map<u32, u32> g_item_label; static std::vector<u32> g_item_ask;  // item of the game (outfit of the story, weapon) -> label of its name, 0 if none
static const char* const WHO[2] = {"jason", "lucia"};
static int who() { return g_who == 0x072B3FF4 ? 0 : g_who == 0xD058819F ? 1 : 2; }

static vise_str_view_t view(const char* s) { return {s, strlen(s)}; }
static bool native(u64 id, std::initializer_list<u64> a, u64* out) {  // game thread
    const vise_host_api_v1* h = g_host; if (!h) return false;
    vise_native_ctx_v1 c = {}; c.size = sizeof c; for (u64 v : a) c.args[c.arg_count++] = v;
    if (h->invoke_native(h->ctx, id, &c) != VISE_OK || !c.return_count) return false;
    *out = c.returns[0]; return true;
}
static bool native2(u64 id, std::initializer_list<u64> a, u64* out) {  // the same with two numbers back, or none
    const vise_host_api_v1* h = g_host; if (!h) return false;
    vise_native_ctx_v1 c = {}; c.size = sizeof c; for (u64 v : a) c.args[c.arg_count++] = v;
    if (h->invoke_native(h->ctx, id, &c) != VISE_OK) return false;
    out[0] = c.returns[0]; out[1] = c.returns[1]; return true;
}
static u32 joaat(const char* s) {  // as the game: capitals count as small letters
    u32 h = 0; for (; *s; s++) { h += (u8)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }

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

static const char* const WORDS[SORTS] = {"fixed", "name", "worn"};
static volatile LONG g_x = 982, g_y = 930;  // thousandths of the screen: right end and middle line of the command this mod draws, one line above the game's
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
        write_file(p, "# Loadout Order. Changes apply within two seconds. Jason and Lucia each have their own order.\r\n"
                      "# sort: fixed (each outfit keeps its place, new ones go last), name, worn (last worn first)\r\nsort_jason=fixed\r\nsort_lucia=fixed\r\n"
                      "# stick: 1 = clicking the right stick on the wheel goes to the next sort, for the character being played\r\nstick=1\r\n"
                      "# key: does the same on the keyboard; a letter, a digit, or none\r\nkey=t\r\n"
                      "# wardrobe: 1 = the Saved Outfits page of the wardrobe is in alphabetical order, 0 = the order of the game; counts the next time the page is opened\r\nwardrobe=1\r\n"
                      "# prompt: 0 = no text on the wheel; the stick and the key still work\r\nprompt=1\r\n"
                      "# weapons, in the wheels on foot and at the trunk, apart from the outfits: fixed (each keeps its place), game (the order of the game), name, used (last used first)\r\nweapons_jason=fixed\r\nweapons_lucia=fixed\r\n"
                      "# where the command shows on screen: its right end, in percent from the left, and its middle, in percent from the top\r\nprompt_x=98.2\r\nprompt_y=93\r\n");
        g_ini = stamp(p); return;
    }
    if (s == g_ini) return;
    g_ini = s; const Sort was = g_choice[who()];
    each_line(read_file(p), [](const std::string& l) {
        std::string k, v; if (!line_value(l, &k, &v)) return;
        for (int w = 0; w < 2; w++) {
            if (k == std::string("sort_") + WHO[w]) { for (int i = 0; i < SORTS; i++) if (v == WORDS[i]) g_choice[w] = (Sort)i; if (v == "trunk" || v == "added") g_choice[w] = S_FIXED; }  // up to 0.4.0
            if (k == std::string("weapons_") + WHO[w]) { for (int i = 0; i < WEAPON_SORTS; i++) if (v == WEAPON_WORDS[i]) g_weapon_sort[w] = (WeaponSort)i; }
        }
        if (k == "wardrobe" && (v == "0" || v == "1")) g_wardrobe = v == "1";
        if (k == "prompt" && (v == "0" || v == "1")) g_prompt = v == "1";
        if (k == "stick" && (v == "0" || v == "1")) g_stick = v == "1";
        if (k == "key") { if (v == "none") g_key = 0; else if (v.size() == 1 && ((v[0] >= 'a' && v[0] <= 'z') || (v[0] >= '0' && v[0] <= '9'))) g_key = v[0] >= 'a' ? v[0] - 32 : v[0]; }
        if (k == "prompt_x" || k == "prompt_y") { char* end; double n = strtod(v.c_str(), &end); if (end != v.c_str() && !*end && n >= 0 && n <= 100) (k == "prompt_x" ? g_x : g_y) = (LONG)(n * 10 + 0.5); }
    });
    if (was != g_choice[who()]) g_again = true;
    for (int w = 0; w < 2; w++) say("settings: %s sort=%s weapons=%s", WHO[w], WORDS[g_choice[w]], WEAPON_WORDS[g_weapon_sort[w]]);
    if (!g_wardrobe) say("settings: wardrobe left in the game's order");
    if (!g_stick) say("settings: right stick off");
    if (!g_prompt) say("settings: no text on the wheel");
}
static void save_sort() {  // only the line of the character being played changes
    const std::string name = std::string("sort_") + WHO[who()], now = name + "=" + WORDS[g_choice[who()]];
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
        u32 who, key, added, worn; if (sscanf(l.c_str(), "weapon %8x %8x %u %u", &who, &key, &added, &worn) == 4) { g_weapons[who][key] = {added, worn}; g_clock = std::max(g_clock, std::max(added, worn)); return; }
        if (sscanf(l.c_str(), "%8x %8x %u %u", &who, &key, &added, &worn) != 4) return;
        g_past[who][key] = {added, worn}; g_clock = std::max(g_clock, std::max(added, worn));
    });
    for (auto& w : g_past) { u32 best = 0; for (auto& p : w.second) if (p.second.worn > best) { best = p.second.worn; g_last_worn[w.first] = p.first; } }
}
static void save_history() {
    if (g_keep) return;
    std::string t = "# Loadout Order: when each outfit was added and last worn. Character, outfit, added, worn (higher = more recent), 0. Weapon: character, weapon, first seen, last used. Delete this file to start again.\r\n"; char b[96];
    for (auto& w : g_past) for (auto& p : w.second) { snprintf(b, sizeof b, "%08X %08X %u %u 0\r\n", w.first, p.first, p.second.added, p.second.worn); t += b; }
    for (auto& w : g_weapons) for (auto& p : w.second) { snprintf(b, sizeof b, "weapon %08X %08X %u %u\r\n", w.first, p.first, p.second.first, p.second.used); t += b; }
    if (!write_file(path(PAST), t)) say("could not write %s", PAST);
}
// Names typed with More Saved Outfits and Rename: the game only knows their number, the text is in that mod's file.
static void typed_names() {
    static u64 last = 0; std::string p = path("saved_outfits_names.txt"); u64 s = stamp(p); if (!s || s == last) return; last = s;
    each_line(read_file(p), [](const std::string& l) { u32 k; int at = 0; if (sscanf(l.c_str(), "%8x=%n", &k, &at) == 1 && at && (k >> 16) == 0x5AFC) { std::string n = l.substr(at); while (!n.empty() && n.back() == '\r') n.pop_back(); g_names[k] = n; } });
    g_again = true;
}

#include "wardrobe.h"

// ---- sorting ----
// The words of a label as the player sees them. VISE only gives the game's own: when another mod changed them (Realistic Guns renames the weapons),
// VISE leaves that out. So the mod asks the game, as the game does in its own "does this label exist": lock, look up, unlock. The lookup is only
// used if that function is, byte for byte, the known one: its bytes hold the way to the four addresses. Otherwise, or without words: VISE's answer.
static const u64 R_EXISTS = 0x1CD5270, R_TEXT_LOCK = 0xAB444B8, R_LOCK = 0x4B40, R_UNLOCK = 0x4D9DAB0, R_WORDS = 0x375D280, ANY_TEXTS = 0xFFFFFFFF00000000ULL;
static const u8 S_EXISTS[74] = {0x56,0x57,0x53,0x48,0x83,0xEC,0x30,0x48,0x8D,0x3D,0x3A,0xF2,0xE6,0x08,0x89,0xCE,0x48,0x89,0xF9,0xE8,0xB8,0xF8,0x32,0xFE,0x48,0xB8,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0x48,0x8D,0x4C,0x24,0x28,0x89,0xF2,0x41,0xB0,0x01,0x48,0x89,0x01,0xE8,0xDC,0x7F,0xA8,0x01,0x48,0x85,0xC0,0x48,0x89,0xF9,0x0F,0x95,0xC3,0xE8,0xFE,0x87,0x0C,0x03,0x89,0xD8,0x48,0x83,0xC4,0x30,0x5B,0x5F};
static int words_locked(u64 base, u32 label, char* out, int size) {  // length, 0 without words, -1 after a fault
    typedef void (*LockFn)(void*); typedef const char* (*WordsFn)(const u64*, u32, bool); void* lock = (void*)(base + R_TEXT_LOCK); int n = 0;
    __try {
        ((LockFn)(base + R_LOCK))(lock);
        __try { const u64 any = ANY_TEXTS; const char* w = ((WordsFn)(base + R_WORDS))(&any, label, true); if (w) { while (n < size - 1 && w[n]) { out[n] = w[n]; n++; } if (w[n]) n = 0; } }
        __finally { ((LockFn)(base + R_UNLOCK))(lock); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { n = -1; }
    out[n > 0 ? n : 0] = 0; return n;
}
static std::string shown_text(u32 label) {  // game thread
    static int state = 0; static u64 base = 0; const vise_host_api_v1* h = g_host; char t[512] = ""; u64 v = 0;
    if (!state && h) {
        vise_target_image_info_v1 game = {}; game.size = sizeof game; u8 now[sizeof S_EXISTS];
        state = h->target_image && h->target_image(h->ctx, &game) == VISE_OK && peek(game.base_address + R_EXISTS, now, sizeof now) && !memcmp(now, S_EXISTS, sizeof now) ? 1 : -1;
        base = game.base_address; say(state > 0 ? "names: as shown by the game" : "names: the game's own, a name changed by another mod is not seen");
    }
    int n = state > 0 ? words_locked(base, label, t, sizeof t) : 0;
    if (n < 0) { state = -1; say("names: error in the game's texts, the game's own names from now on"); }
    if (n <= 0) { t[0] = 0; if (!native(N_LABEL, {label, (u64)t, sizeof t}, &v) || !v || v >= sizeof t) t[0] = 0; t[sizeof t - 1] = 0; }
    std::string s = t; for (size_t i; (i = s.find("\xC2\xA0")) != std::string::npos;) s.replace(i, 2, " ");  // the space that does not break the line: sorted like any other
    return s;
}
static void need_name(u32 k) { if (k && !g_names.count(k) && std::find(g_ask.begin(), g_ask.end(), k) == g_ask.end()) g_ask.push_back(k); }
static void ask_item(u32 k) { if (std::find(g_item_ask.begin(), g_item_ask.end(), k) == g_item_ask.end()) g_item_ask.push_back(k); }
static void name_slots(std::vector<Outfit>& v) { for (Outfit& o : v) if (!o.slot) { auto s = g_item_label.find(o.key); if (s != g_item_label.end() && s->second) o.label = s->second; } else { auto s = g_slots.find((u64)g_who << 32 | o.slot); if (s != g_slots.end()) { o.label = s->second.label; o.number = s->second.number; } } }
static void need_names(const std::vector<Outfit>& v) { for (const Outfit& o : v) { need_name(o.label); if (o.slot) g_slot_ask.push_back({g_who, o.slot, o.key}); else { need_name(o.key); if (!g_item_label.count(o.key)) ask_item(o.key); } } }
// An outfit of the story is an item of the game's database, or a set of items. As the wheel does: the short title if there is one, otherwise the name; without any data, the item is the label.
static const u64 N_IS_ITEM = 0x77CCC02E92A2AE4EULL, N_IS_SET = 0x916359D1BCF77ED5ULL, N_ITEM_TEXTS = 0x2398539F4790833DULL, N_SET_TEXTS = 0xC8D72D9C8B3C4EF6ULL;
static const u32 TITLE_TEXT = 0x00DCA6E6, NAME_TEXT = 0x73186832;
static u32 item_label(u32 item) {  // game thread
    u64 r[2] = {}, data[3] = {}; u64 texts = 0;
    if (native2(N_IS_ITEM, {item, 0}, r) && (r[0] & 0xFF)) texts = N_ITEM_TEXTS; else if (native2(N_IS_SET, {item, 0}, r) && (r[0] & 0xFF)) texts = N_SET_TEXTS; else return 0;
    if (!native2(texts, {item, (u64)data, 0}, r) || !(r[0] & 0xFF) || (!data[1] && !data[2])) return item;
    u32 n = 0, step = 0, name = 0; if (!get(data[2] + 8, &n) || !get(data[2] + 16, &step) || n > 256 || step < 8 || step > 256) return 0;  // an array of the script: number of items, size of one, items from +28h
    for (u32 i = 0; i < n; i++) { u32 p[2]; if (!get(data[2] + 0x28 + (u64)i * step, &p)) break; if (p[1] == TITLE_TEXT && p[0]) return p[0]; if (p[1] == NAME_TEXT && !name) name = p[0]; }
    return name;
}
static void ask_items() {
    for (int i = 0; i < 8 && !g_item_ask.empty(); i++) {
        const u32 k = g_item_ask.back(), l = item_label(k); g_item_ask.pop_back(); g_item_label[k] = l; need_name(l); g_again = true;
        static int told = 0; if (told++ < 80) say("item %08X: label %08X", k, l);
    }
}
static void ask_slots() {  // game thread
    static const u32 FIXED[4][2] = {{0x1D58649E, 0xB8A5D2B2}, {0x687CB981, 0xB8A5D2B2}, {0x41E5E6B6, 0x7EA06CD0}, {0x44A72B72, 0xA09CDC81}};  // scuba gear (two), gymwear, swimwear: the script names them itself
    for (const Slot& s : g_slot_ask) {
        SlotName n = {0, 0}; u64 r = 0; for (auto& f : FIXED) if (f[0] == s.slot) n.label = f[1];
        if (!n.label) {
            if (!native(N_SLOT, {s.who, s.slot}, &r)) { if (!s.key) continue; static bool told = false; if (!told) { told = true; say("sorting: the names of the saved outfits cannot be read"); } }
            else if (r) { n.label = (u32)r; if (native(N_SLOT_NUMBER, {s.who, s.slot}, &r) && (int)r > 0 && (int)r < 1000) n.number = (int)r + 1; }
        }
        if (!n.label) n.label = s.key;
        need_name(n.label); if (!s.key) { g_shelf[(u64)s.who << 32 | s.slot] = n; continue; }  // asked for the wardrobe
        SlotName& was = g_slots[(u64)s.who << 32 | s.slot];
        if (was.label != n.label || was.number != n.number) { was = n; g_again = true; static int told = 0; if (told++ < 40) say("slot %08X of %08X: label %08X number %d", s.slot, s.who, n.label, n.number); }
    }
    g_slot_ask.clear();
}
#include "weapons.h"
static void dump(const char* what, u64 a) { u64 q[8]; if (peek(a, q, sizeof q)) say("  %s %llX: %llX %llX %llX %llX %llX %llX %llX %llX", what, a, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7]); else say("  %s %llX: not readable", what, a); }
// Tells what is in the list, item by item, once for each different list. True if it was told.
static bool describe(const List& li, int sel) {
    static std::vector<u64> seen; const Sort sort = g_choice[who()]; std::vector<Outfit> v; std::vector<std::string> lines; char b[256];
    u64 id = 0xcbf29ce484222325ULL; auto mix = [&](u64 x) { id = (id ^ x) * 0x100000001b3ULL; }; mix(g_who); mix(sort); mix(li.count); mix(sel);
    for (int i = 0; i < li.count; i++) {
        Fields f; u64 q[7] = {}; const char* mark = i == sel ? " (selected)" : "";
        if (!get(li.all[i] + g_layout.object, &f)) { snprintf(b, sizeof b, "  %d: not readable", i); mix(1); }
        else if (like_outfit(f)) {
            std::vector<Outfit> one = {{li.all[i], f.key, f.label, i, 0, 0}}; bool twice = false; for (const Outfit& o : v) twice |= o.key == f.key; name_slots(one);
            snprintf(b, sizeof b, "  %d: outfit %08X label %08X \"%.100s\"%s%s", i, f.key, one[0].label, name_of(one[0], g_names).c_str(), twice ? " (same as another)" : "", mark);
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
    seen.push_back(id); say("sorting: %d items, %d like outfits, character %08X (%s), sort=%s", li.count, (int)v.size(), g_who, who() < 2 ? WHO[who()] : "unknown", sort == TRUNK ? "trunk" : WORDS[sort]);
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
    order(v, g_choice[who()], g_trunk, g_names, g_past[g_who]);
    int now = sel; if (place(li, v, &now) && now != sel) *(volatile int*)selected = now;
    if (tell) { std::string s; char b[16]; for (const Outfit& o : v) { snprintf(b, sizeof b, " %d", o.place); s += b; } say("sorting: outfits now in this order (numbers above):%.300s", s.c_str()); }
    // the game can list the trunk again while the wheel is open: if the wheel is not near on the stack that time, the one we had is still the one
    const bool had = g_has_wheel; Wheel found; const bool near_by = find_wheel(selected, g_layout, owner, &found), kept = !near_by && had && read_wheel(g_wheel.at, g_layout, owner, &found);
    if (near_by || kept) g_wheel = found; g_has_wheel = near_by || kept;
    static int told = 0; if (kept && told++ < 5) say("sorting: listed again, same wheel");
    if (!g_has_wheel && had) { say("sorting: the wheel we had no longer fits, owner %llX %llX %llX", owner.q0, owner.q10, owner.q18); dump("wheel", g_wheel.at); dump("source", g_wheel.source); u64 s; if (get(g_wheel.at + g_layout.object + 0x38, &s) && s != g_wheel.source) dump("source now", s); }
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
    order(v, g_choice[who()], g_trunk, g_names, g_past[g_who]);
    int now = sel; if (place(li, v, &now)) {
        if (now != sel) *(volatile int*)at = now;
        static int told = 0; if (told++ < 20) { std::string s; for (const Outfit& o : v) s += " \"" + name_of(o, g_names) + "\""; say("sorting: open wheel now in this order:%.300s", s.c_str()); }
    }
    return true;
}
static void safe_list(u64 list, u64 selected) { __try { on_list(list, selected); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; if (n++ < 5) say("sorting: error in the list"); } }
static void locked_list(u64 list, u64 selected) { Lock l; safe_list(list, selected); }
static void my_native(Call* c) {  // the game calls it without arguments: only our call has two
    if (c && c->count == 2 && c->args) locked_list(c->args[0], c->args[1]);
    g_native(c);
}

// ---- command on screen ----
enum Pad { KEYBOARD, XBOX, PLAYSTATION };
static volatile LONG g_shown = -1, g_french = 0, g_pad = XBOX; static volatile LONG64 g_until = 0;  // shown: the sort, and BLOCKED when the weapons cannot be changed
static const LONG BLOCKED = 16;
static std::string words(LONG s) {
    static const char* const T[2][SORTS] = {{"FIXED", "ALPHABETICAL", "LAST WORN"}, {"FIG\xC3\x89", "ALPHAB\xC3\x89TIQUE", "DERNI\xC3\x88RE PORT\xC3\x89" "E"}};
    return std::string(g_french ? "TRIER : " : "SORT: ") + T[g_french ? 1 : 0][s % BLOCKED % SORTS] + (s < BLOCKED ? "" : g_french ? " (ARMES : ORDRE DU JEU)" : " (WEAPONS: GAME ORDER)");
}
static const u32 CANVAS_NEEDS = offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*);
static struct { u32 id; std::string what; Picture p; void* ctx; void(VISE_CALL* destroy)(void*, uint32_t); } g_canvas = {};  // the picture VISE holds: made again only when it changes
static std::wstring wide(const std::string& s) { std::wstring w(s.size(), 0); w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size())); return w; }
static void drop_canvas() { if (g_canvas.id && g_canvas.destroy) g_canvas.destroy(g_canvas.ctx, g_canvas.id); g_canvas.id = 0; }
// The game's own picture of the button: scripts\outfit_order.luau says every second it can draw it, and is told where.
static const char BUTTON[] = "outfit_order:button", COMMAND[] = "outfit_order:command";
static vise_handle_t g_button_event = {0, 0}; static volatile LONG g_button = 0; static volatile LONG64 g_button_at = 0;  // width of the button, in thousandths of its height
static void VISE_CALL on_button(void*, vise_str_view_t, vise_str_view_t p) {
    std::string s(p.data ? p.data : "", p.data ? p.len : 0); size_t a = s.find("\"ratio\":"); double r = a == std::string::npos ? 0 : atof(s.c_str() + a + 8);
    if (r > 0.3 && r < 4) { InterlockedExchange(&g_button, (LONG)(r * 1000)); InterlockedExchange64(&g_button_at, (LONG64)GetTickCount64()); }
}
static bool game_button() { return g_button && (LONG64)GetTickCount64() - g_button_at < 3000; }
static void tell_script(bool on) {  // when it changes, and five times a second while it shows: the script stops by itself without news
    static bool was = false; static ULONGLONG at = 0; ULONGLONG now = GetTickCount64(); if (on == was && (!on || now - at < 200)) return; was = on; at = now;
    const vise_host_api_v1* h = g_host; if (!h || !h->emit_event) return;
    char t[96]; sprintf(t, "{\"on\":%d,\"x\":%ld,\"y\":%ld}", on, g_x, g_y); h->emit_event(h->ctx, view(COMMAND), view(t), VISE_EVENT_EMIT_DEFERRED);
}
static bool draw_picture(const vise_draw_api_v1* d, const std::string& t, const char* k, bool round) {
    if (d->size < CANVAS_NEEDS || !d->create_canvas || !d->update_canvas || !d->draw_canvas || !d->destroy_canvas) return false;
    const int space = round && game_button() ? (int)lroundf(d->viewport_height * 0.0254f * g_button / 1000) : 0;
    std::string what = t + "|" + k + "|" + std::to_string((int)d->viewport_height) + "|" + std::to_string(space);
    if (what != g_canvas.what) {
        drop_canvas(); g_canvas.what = what; g_canvas.ctx = d->ctx; g_canvas.destroy = d->destroy_canvas; Picture& p = g_canvas.p; p = command_picture(wide(t), wide(k), round, d->viewport_height, space);
        if (!p.rgba.empty()) g_canvas.id = d->create_canvas(d->ctx, p.w, p.h);
        if (g_canvas.id && !d->update_canvas(d->ctx, g_canvas.id, p.rgba.data(), p.rgba.size(), p.w * 4)) drop_canvas();
        static bool told = false; if (!g_canvas.id && !told) { told = true; say("the command is shown in VISE's font: no picture"); }
    }
    const Picture& p = g_canvas.p; if (!g_canvas.id) return false;
    const float x = floorf(d->viewport_width * g_x / 1000 + 0.5f) - p.w + p.edge, y = floorf(d->viewport_height * g_y / 1000 - p.h / 2.f + 0.5f);
    return d->draw_canvas(d->ctx, g_canvas.id, (std::max)(0.f, x), y, (float)p.w, (float)p.h, 1, 1, 1, 1) != 0;
}
static void VISE_CALL on_hud(void*, const vise_draw_api_v1* d) {
    LONG s = g_shown, pad = g_pad; if (s < 0 || (LONG64)GetTickCount64() > g_until || !d || d->size < DRAW_NEEDS || d->viewport_height < 1) return;
    std::string t = words(s);
    const char letter[2] = {(char)g_key, 0}; const char* k = pad == KEYBOARD ? letter : pad == PLAYSTATION ? "R3" : "RS";
    if (draw_picture(d, t, k, pad != KEYBOARD)) return;
    const float size = d->viewport_height * 0.021f, key = size * 1.2f; float w = 0, h = 0, kw = 0, kh = 0;  // an older VISE: the same line in its own font
    vise_str_view_t v = view(t.c_str()), kv = view(k); d->measure_text_px(d->ctx, v, size, VISE_TEXT_WEIGHT_BOLD, &w, &h); d->measure_text_px(d->ctx, kv, size * 0.7f, VISE_TEXT_WEIGHT_BOLD, &kw, &kh);
    const float x = d->viewport_width * g_x / 1000 - key, y = d->viewport_height * g_y / 1000, left = x - size * 0.6f - w, e = size * 0.08f;
    for (int i = 0; i < 4; i++) d->draw_text_px(d->ctx, left + (i & 1 ? e : -e), y - h / 2 + (i & 2 ? e : -e), v, size, VISE_TEXT_WEIGHT_BOLD, 0, 0, 0, 1, VISE_TEXT_ALIGN_LEFT);
    d->draw_text_px(d->ctx, left, y - h / 2, v, size, VISE_TEXT_WEIGHT_BOLD, 1, 1, 1, 1, VISE_TEXT_ALIGN_LEFT);
    d->draw_rect(d->ctx, x, y - key / 2, key, key, 1, 1, 1, 1, pad == KEYBOARD ? key * 0.2f : key / 2);
    d->draw_text_px(d->ctx, x + key / 2, y - kh / 2, kv, size * 0.7f, VISE_TEXT_WEIGHT_BOLD, 0.05f, 0.05f, 0.05f, 1, VISE_TEXT_ALIGN_CENTER);
}

// ---- every frame ----
static int g_xinput = -1;  // the pad XInput sees, or -1
static bool stick_down() {
    typedef DWORD(WINAPI * Get)(DWORD, XINPUT_STATE*); static Get get = 0; static bool looked = false; static ULONGLONG next = 0; int& pad = g_xinput;
    if (!looked) { looked = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (m) get = (Get)GetProcAddress(m, "XInputGetState"); }
    XINPUT_STATE s = {}; if (get && pad >= 0 && get(pad, &s) == 0) return s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB;
    pad = -1; ULONGLONG now = GetTickCount64();
    if (get && now >= next) {  // asking for a pad that is not there is slow
        next = now + 1000; for (int i = 0; i < 4 && pad < 0; i++) if (get(i, &s) == 0) pad = i;
        if (pad >= 0) return s.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB;
    }
    u64 a = 0, b = 0;  // a pad only the game sees (a PlayStation pad without Steam, for example): ask the game
    native(N_PRESSED, {2, joaat("INPUT_GAME_MENU_RS")}, &a); native(N_PRESSED, {2, joaat("INPUT_SCRIPT_RS")}, &b); return (a | b) & 1;
}
static bool sony_pad() {  // is a pad made by Sony plugged in, by cable or Bluetooth
    UINT n = 0; if (GetRawInputDeviceList(0, &n, sizeof(RAWINPUTDEVICELIST)) || !n || n > 256) return false;
    std::vector<RAWINPUTDEVICELIST> v(n); n = GetRawInputDeviceList(v.data(), &n, sizeof v[0]); if (n == (UINT)-1) return false;
    for (UINT i = 0; i < n && i < v.size(); i++) {
        RID_DEVICE_INFO d = {}; d.cbSize = sizeof d; UINT z = sizeof d; if (v[i].dwType != RIM_TYPEHID || (int)GetRawInputDeviceInfoW(v[i].hDevice, RIDI_DEVICEINFO, &d, &z) <= 0) continue;
        if (d.hid.dwVendorId == 0x054C && d.hid.usUsagePage == 1 && (d.hid.usUsage == 4 || d.hid.usUsage == 5)) return true;
    }
    return false;
}
static volatile LONG g_key_hit = 0;
static void VISE_CALL on_key(void*, uint32_t vk, int32_t down, uint32_t mods) {  // may be another thread: only notes it
    if (down && vk == (uint32_t)g_key && !(mods & (VISE_KEY_MOD_REPEAT | VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT))) InterlockedExchange(&g_key_hit, 1);
}
// The line at the bottom: while the wheel is on the outfits, and for a moment after a change.
static void prompt(bool open, bool changed) {
    static bool was = false, sony = false; static ULONGLONG until = 0; static int seen = -2; ULONGLONG now = GetTickCount64(); u64 kb = 0;
    if (open && !was) sony = sony_pad(); if (!open && was) { static int told = 0; seen = -2; if (told++ < 20) say("wheel: closed"); } was = open;
    if (changed) until = now + 1800;
    int at = open ? direction(g_wheel, g_layout) : -1; const bool on = open && (at == OUTFITS || now < until);
    if (open && at != seen) { static int told = 0; seen = at; if (told++ < 40) say("wheel: direction %d%s", at, at == OUTFITS ? " (outfits): the command is shown" : ""); }
    if (!on || who() > 1) { InterlockedExchange(&g_shown, -1); tell_script(false); return; }
    const Pad pad = native(N_KEYBOARD, {0}, &kb) && (kb & 1) ? KEYBOARD : sony ? PLAYSTATION : XBOX;
    if (!g_prompt || (pad == KEYBOARD ? !g_key || !g_keys.id : !g_stick)) { InterlockedExchange(&g_shown, -1); tell_script(false); return; }  // turned off
    const LONG what = g_choice[who()] + (g_weapons_off && g_weapon_sort[who()] != W_GAME ? BLOCKED : 0);
    // drawn by this mod: the game takes a command of ours while the wheel is open, but does not show it
    InterlockedExchange(&g_pad, pad); InterlockedExchange64(&g_until, (LONG64)now + 500); InterlockedExchange(&g_shown, what); tell_script(pad != KEYBOARD);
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
    hook_rank(); weapons_tick();
    bool open = wheel_open();
    if (now - slow >= 1000) {
        slow = now; u64 v;
        if (native(N_LANGUAGE, {}, &v)) g_french = (u32)v == joaat("fr") || (u32)v == joaat("fr-fr");
        settings(); typed_names(); wardrobe_ask();
        if (g_save) { g_save = false; save_history(); }
        static int turn = 0; if (++turn % 5 == 0) for (auto& w : g_weapons) for (auto& p : w.second) { auto l = g_item_label.find(p.first); if (l != g_item_label.end() && l->second && std::find(g_ask.begin(), g_ask.end(), l->second) == g_ask.end()) g_ask.push_back(l->second); }  // another mod can rename the weapons at any time (Realistic Guns)
    }
    ask_slots(); ask_items();
    for (int i = 0; i < 8 && !g_ask.empty(); i++) {
        const u32 k = g_ask.back(); g_ask.pop_back(); const std::string now_named = shown_text(k); auto had = g_names.find(k); if (had != g_names.end() && had->second == now_named) continue;
        g_names[k] = now_named; g_again = true;
        static int told = 0; if (told++ < 120) say("name %08X: \"%s\"", k, g_names[k].c_str());
    }
    const int at = open ? direction(g_wheel, g_layout) : -1; const bool here = open && (at == OUTFITS || at < 0);  // not while the player is on the masks, the bag...
    bool hit = InterlockedExchange(&g_key_hit, 0) && here, changed = false; const char* by = "key";
    if (here && g_stick) { bool d = stick_down(); if (d && !down) { hit = true; by = "right stick"; } down = d; } else down = true;  // held before being on the outfits: does not count
    if (hit && who() < 2) {
        settings();  // a change made just now, before the file is written again
        Sort& sort = g_choice[who()]; const Sort was = sort; sort = (Sort)((sort + 1) % SORTS);
        if (sort_open_wheel()) { changed = true; say("%s: %s sort=%s", by, WHO[who()], WORDS[sort]); save_sort(); g_again = false; } else sort = was;  // no trunk in this wheel
    }
    prompt(open, changed);
    if (g_again && open && sort_open_wheel()) g_again = false;
}
static void safe_tick() { __try { tick(); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; g_has_wheel = false; if (n++ < 5) say("sorting: error in the tick"); } }
static void VISE_CALL on_tick(void*, double) { Lock l; safe_tick(); }

static void start_sorting(const vise_host_api_v1* h) {
    if (h->abi_major != VISE_ABI_MAJOR || h->abi_minor < 8 || h->size < HOST_NEEDS) { say("sorting: off, this VISE is too old (interface %d.%d, 1.8 needed)", h->abi_major, h->abi_minor); return; }
    g_host = h;
    if (h->register_tick(h->ctx, on_tick, 0, &g_tick) != VISE_OK) { say("sorting: off, VISE refused the tick"); g_host = 0; return; }
    if (h->register_hud(h->ctx, on_hud, 0, &g_hud) != VISE_OK) say("no command on screen: VISE refused the drawing");
    if (!h->subscribe_event || h->subscribe_event(h->ctx, view(BUTTON), on_button, 0, &g_button_event) != VISE_OK) g_button_event.id = 0;
    if (!h->register_key || h->register_key(h->ctx, on_key, 0, &g_keys) != VISE_OK) { g_keys.id = 0; say("no key: VISE refused the keyboard"); }
}
static void stop_sorting() {  // VISE has already removed the hook: the script's call then only gets its 32
    const vise_host_api_v1* h = g_host; if (!h) return;
    if (g_button_event.id && h->unsubscribe_event) h->unsubscribe_event(h->ctx, g_button_event);
    if (g_keys.id && h->unregister_key) h->unregister_key(h->ctx, g_keys); if (g_hud.id) h->unregister_hud(h->ctx, g_hud); if (g_tick.id) h->unregister_tick(h->ctx, g_tick);
    drop_canvas();
    Lock l; if (g_save) save_history(); g_save = false; g_has_wheel = false; g_host = 0; InterlockedExchange(&g_hooked, 0); g_ranked = false; g_inventory = 0;
}
