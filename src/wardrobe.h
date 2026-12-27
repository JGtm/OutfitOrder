// The "Saved Outfits" page of the wardrobe in alphabetical order: saved outfits first, by name, then the empty places in the game's order,
// so "save the outfit" still takes the first empty one.
//
// The game keeps the rows of its shop menus in memory; the menu script copies those of the page when it is opened. A list is an address and
// a number of rows. This plugin never changes rows in place: it makes the whole sorted list elsewhere, never frees it, and then only
// replaces the address, in one go; the number stays the same. Whoever was reading the old list still has it, whole.
// The layout of these lists comes from Vausito's More Saved Outfits and Rename (MIT), whose added rows are sorted with the others.
#pragma once
#include <set>
typedef unsigned short u16;
static const u64 R_SHOP = 0xABB8E50, R_STORE = 0x78ABA10;  // in the game: address of the shop menus in use; the outfits saved by each character
static const u64 N_ITEM = 0x4023EC4D016F5443ULL;           // ITEMDATABASE_FILLOUT_ITEM_INFO (item, 9 numbers, 0): the seventh is the slot of the wardrobe
static const u32 ROW = 24;
static const u32 ITEMS[10] = {0x08BD7232,0x1B501757,0x698933EC,0x5B4B9771,0x4CD67A87,0x3EAFDE3A,0xB20AC4EE,0xA518AB0A,0x967E0DD5,0x4C28756B};  // the game's rows, in order
static const u32 SLOTS_OF_GAME[10] = {0x880274E1,0x9C0B9D3B,0x9DC7A0B3,0xB8A05664,0xCA6379EA,0xE251A9C6,0xFD375F91,0xFEFD631D,0x563E915A,0x6D89BEDC};  // their slots, in another order
struct Head { u64 p; u16 n, cap; u32 pad; };
struct Page { u64 rows; u32 menu, who; Head seen; bool told; };
static std::vector<u32> g_rows_ask;                  // items whose slot is wanted
static std::map<u32, u32> g_slot_of;                 // item -> slot
static std::map<u32, std::set<u32>> g_filled;        // character -> slots with an outfit
static u8* volatile g_game = 0;

// An item of the page: 0-9 the game's, then those added by More Saved Outfits by number; -1 anything else, which never moves.
static int row_rank(u32 item) { for (int i = 0; i < 10; i++) if (ITEMS[i] == item) return i; return (item >> 16) == 0x5AFD ? 10 + (int)(item & 0xFFFF) : -1; }
static bool good(u64 p) { return p >= 0x10000 && p < 0x7FFFFFFF0000ULL && !(p & 7); }
static bool rows_at(u64 at, u32 size, std::vector<u8>* out, Head* h) {
    if (!good(at) || !peek(at, h, sizeof *h) || h->cap < h->n) return false;
    out->resize((size_t)h->n * size); return !h->n || (h->p >= 0x10000 && peek(h->p, out->data(), out->size()));
}
static u32 item_of(const std::vector<u8>& v, size_t i) { u32 k; memcpy(&k, &v[i * ROW], 4); return k; }
static bool is_page(const std::vector<u8>& v) {  // the game's ten rows, each once
    if (v.size() / ROW > MAX_ITEMS) return false;
    std::set<u32> all; for (size_t i = 0; i < v.size() / ROW; i++) if (row_rank(item_of(v, i)) >= 0 && !all.insert(item_of(v, i)).second) return false;
    for (u32 k : ITEMS) if (!all.count(k)) return false; return true;
}
static bool walk(u64 node, u32 menu, int depth, int* budget, std::vector<Page>* found) {
    Head h; std::vector<u8> v; if (depth > 12 || --*budget < 0 || !rows_at(node + 0x28, ROW, &v, &h)) return false;
    if (is_page(v)) { bool twice = false; for (Page& p : *found) twice |= p.rows == node + 0x28; if (!twice) found->push_back({node + 0x28, menu, menu == 0x584369CB ? 0x072B3FF4u : menu == 0xD1F7F979 ? 0xD058819Fu : 0u, {}, false}); }
    if (!rows_at(node + 0x18, 8, &v, &h)) return false;
    for (u32 i = 0; i < h.n; i++) { u64 c; memcpy(&c, &v[8 * i], 8); if (!walk(c, menu, depth + 1, budget, found)) return false; }
    return true;
}
static bool find_pages(u64 root, std::vector<Page>* found) {
    Head h, hn; std::vector<u8> menus, v; int budget = 65536; found->clear(); if (!rows_at(root + 0x10, 40, &menus, &h)) return false;
    for (u32 i = 0; i < h.n; i++) {
        u32 menu; memcpy(&menu, &menus[40 * i], 4); if (!rows_at(h.p + 40ull * i + 8, 8, &v, &hn)) return false;
        for (u32 j = 0; j < hn.n; j++) { u64 c; memcpy(&c, &v[8 * j], 8); if (!walk(c, menu, 1, &budget, found)) return false; }
    }
    return true;
}
static bool read_filled(std::map<u32, std::set<u32>>* out) {
    u64 e; u16 n; out->clear(); if (!get((u64)g_game + R_STORE, &e) || !get((u64)g_game + R_STORE + 8, &n) || !n || n > 16) return false;
    for (int i = 0; i < n; i++, e += 0x948) {
        u32 who; u64 t; u16 c; if (!get(e, &who) || !get(e + 0x10, &t) || !get(e + 0x18, &c) || c > 1024) return false;
        std::vector<u32> q(c * 4); if (c && !(t >= 0x10000 && peek(t, q.data(), c * 16ull))) return false;
        for (int j = 0; j < c; j++) if (q[4 * j + 2]) (*out)[who].insert(q[4 * j]);
    }
    return true;
}
// The order wanted: for each place, the row that goes there. False: something is not known yet. sorted = false: the game's own order.
static bool wanted(const std::vector<u8>& v, u32 who, bool sorted, std::vector<u32>* order) {
    struct Row { u32 at; int rank, group; std::string name; }; std::vector<Row> rows; const u32 n = (u32)(v.size() / ROW); order->resize(n); std::set<u32> slots;
    for (u32 i = 0; i < n; i++) {
        (*order)[i] = i; const u32 item = item_of(v, i); Row r = {i, row_rank(item), 0, ""}; if (r.rank < 0) continue;
        if (sorted) {
            auto s = g_slot_of.find(item); if (s == g_slot_of.end() || !slots.insert(s->second).second) return false;
            auto f = g_filled.find(who); r.group = f != g_filled.end() && f->second.count(s->second) ? 0 : 2;
            if (!r.group) {
                auto l = g_shelf.find((u64)who << 32 | s->second); if (l == g_shelf.end() || (l->second.label && !g_names.count(l->second.label))) return false;
                r.name = name_of({0, 0, l->second.label, 0, s->second, l->second.number}, g_names); if (r.name.empty()) r.group = 1;  // saved, without a name
            }
        }
        rows.push_back(r);
    }
    std::vector<Row> to = rows;
    std::stable_sort(to.begin(), to.end(), [](const Row& a, const Row& b) { if (a.group != b.group) return a.group < b.group; int c = a.group ? 0 : compare_names(a.name, b.name); return c ? c < 0 : a.rank < b.rank; });
    for (size_t i = 0; i < rows.size(); i++) (*order)[rows[i].at] = to[i].at;
    return true;
}
static u8* new_rows(size_t size) {  // never freed: the game keeps the address
    static u8* block = 0; static size_t left = 0; size = (size + 63) & ~(size_t)63;
    if (size > left) { left = std::max<size_t>(size, 0x10000); block = (u8*)VirtualAlloc(0, left, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); if (!block) { left = 0; return 0; } }
    u8* r = block; block += size; left -= size; return r;
}
static bool swap_rows(u64 at, u64 was, u64 now) {
    MEMORY_BASIC_INFORMATION m; if (VirtualQuery((void*)at, &m, sizeof m) != sizeof m || m.State != MEM_COMMIT || !(m.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (m.Protect & PAGE_GUARD)) return false;
    __try { return InterlockedCompareExchange64((volatile LONG64*)at, (LONG64)now, (LONG64)was) == (LONG64)was; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void wardrobe_ask() {  // game thread, once a second
    for (u32 item : g_rows_ask) if (!g_slot_of.count(item)) {
        u32 info[16] = {0}; u64 r = 0; if (!native(N_ITEM, {item, (u64)info, 0}, &r) || !(r & 0xFF) || info[0] != item) continue;
        const int rank = row_rank(item); const u32 s = info[6]; bool ok = rank >= 10 && s == (0x5AFE0000u | (item & 0xFFFF)); if (rank >= 0 && rank < 10) for (u32 k : SLOTS_OF_GAME) ok |= k == s;
        if (ok) g_slot_of[item] = s; else { static int told = 0; if (told++ < 5) say("wardrobe: row %08X has an unexpected slot %08X", item, s); }
    }
    if (g_wardrobe) for (auto& w : g_filled) for (auto& s : g_slot_of) if (w.second.count(s.second)) g_slot_ask.push_back({w.first, s.second, 0});
}
static void wardrobe_look() {  // our own thread, once a second: finding the pages takes too long for the game's
    static std::vector<Page> pages; static u64 root = 0; static ULONGLONG next = 0; static int writes = 0; static const char* told = 0; static std::set<u64> changed;
    auto once = [](const char* t) { if (told != t) { told = t; say("wardrobe: %s", t); } };
    if (!g_host || writes > 300) return;
    if (!g_game) { const vise_host_api_v1* host = g_host; vise_target_image_info_v1 i = {}; i.size = sizeof i; if (host && host->target_image && host->target_image(host->ctx, &i) == VISE_OK) g_game = (u8*)i.base_address; if (!g_game) return; }
    u64 now; if (!get((u64)g_game + R_SHOP, &now) || !good(now)) return;  // not loaded yet
    Head h; std::vector<u8> v; bool same = now == root && !pages.empty(); for (Page& p : pages) same = same && rows_at(p.rows, ROW, &v, &h) && is_page(v);
    if (!same) {
        if (GetTickCount64() < next) return; next = GetTickCount64() + 5000; root = now;
        if (!find_pages(root, &pages) || pages.size() > 8) { pages.clear(); once("the shop menus are not as expected, nothing changed"); return; }
        if (pages.empty()) { once("no Saved Outfits page found, nothing changed"); return; }
        for (Page& p : pages) say("wardrobe: page %08X found (%s)", p.menu, p.who == 0x072B3FF4 ? "Jason" : p.who == 0xD058819F ? "Lucia" : "unknown character, left alone");
        told = 0;
    }
    std::map<u32, std::set<u32>> filled; if (!read_filled(&filled)) return;
    { Lock l; g_filled = filled; }
    for (Page& p : pages) {
        if (!p.who || !rows_at(p.rows, ROW, &v, &h) || !is_page(v)) continue;
        const bool calm = !memcmp(&p.seen, &h, 12); p.seen = h; if (!calm) continue;  // another mod may be adding rows: the list must be the same for a second
        const u32 n = h.n; std::vector<u32> order; bool sorted;
        { Lock l; sorted = g_wardrobe; for (u32 i = 0; i < n; i++) { u32 k = item_of(v, i); if (row_rank(k) >= 0 && !g_slot_of.count(k) && std::find(g_rows_ask.begin(), g_rows_ask.end(), k) == g_rows_ask.end()) g_rows_ask.push_back(k); }
          if ((!sorted && !changed.count(p.rows)) || !wanted(v, p.who, sorted, &order)) continue; }  // off: only undoes what we did
        bool change = false; for (u32 i = 0; i < n; i++) change |= order[i] != i; if (!change) continue;
        u8* list = new_rows((size_t)std::max(h.n, h.cap) * ROW); if (!list) return;
        for (u32 i = 0; i < n; i++) memcpy(list + i * ROW, &v[order[i] * ROW], ROW);
        MemoryBarrier(); Head again; if (!peek(p.rows, &again, sizeof again) || memcmp(&again, &h, 12)) continue;
        if (!swap_rows(p.rows, h.p, (u64)list)) { if (!p.told) { p.told = true; say("wardrobe: page %08X could not be changed", p.menu); } continue; }
        p.seen.p = (u64)list; writes++; changed.insert(p.rows);
        Lock l; std::string t; char b[32];
        for (u32 i = 0; i < n; i++) { u32 k = item_of(v, order[i]); auto s = g_slot_of.find(k); auto f = g_filled.find(p.who); if (s == g_slot_of.end() || f == g_filled.end() || !f->second.count(s->second)) continue; auto w = g_shelf.find((u64)p.who << 32 | s->second);
            snprintf(b, sizeof b, "%s%08X ", t.empty() ? "" : ", ", s->second); t += b; if (w != g_shelf.end()) t += "\"" + name_of({0, 0, w->second.label, 0, s->second, w->second.number}, g_names) + "\""; }
        say("wardrobe: %s, %u rows, %s: %s", p.who == 0x072B3FF4 ? "Jason" : "Lucia", n, sorted ? "by name" : "the game's order", t.c_str());
        if (writes > 300) say("wardrobe: changed too many times, stopped until the next start");
    }
}
static void safe_look() { __try { wardrobe_look(); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; if (n++ < 5) say("wardrobe: error while looking"); } }
