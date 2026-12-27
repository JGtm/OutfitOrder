// The outfits as the game's script holds them in memory, and the orders they can be put in.
//
// The script gives us its list. An outfit of the story or from a shop is an object {q0, u32 key, q10, q18, q20, u32 label}: q0, q10 and q18
// are the same for all and the key is different for each. An outfit saved in the wardrobe is another object, {u32 slot, u32 key, q8, q10}:
// q8 and q10 are the q0 and q10 of the others. The clothes worn without being saved are such an object too, without a key: they stay first. How far the fields are from the start of an object, and the items from the
// start of an array, is found once by looking for a place where all this is true. Every address is read with peek first.
#pragma once
#include <vector>
#include <algorithm>
#include <map>
#include <string>
enum Sort { TRUNK, NAME, ADDED, WORN, SORTS };
struct Outfit { u64 at; u32 key, label; int place; u32 slot; int number; };  // at: the object; place: where it is in the list; slot: of the wardrobe, or 0; number: shown after the name, or 0
struct Layout { int object, array; };
struct Past { u32 added, worn; bool gone; };            // counters, not dates: a higher one is more recent; 0 = never
typedef std::map<u32, Past> History;                    // by outfit key, for one character

static bool peek(u64 a, void* to, size_t n);
template <class T> static bool get(u64 a, T* v) { return a >= 0x10000 && a < 0x7FFFFFFFFFFFULL && peek(a, v, sizeof *v); }

static const int MAX_ITEMS = 256;
struct List { u64 items; int count; std::vector<u64> all; };

static bool read_list(u64 list, const Layout& l, List* out) {
    u64 arr; int n; if ((list & 7) || !get(list + l.object, &arr) || !get(list + l.object + 8, &n) || n < 1 || n > MAX_ITEMS || (arr & 7) || arr < 0x10000) return false;
    out->items = arr + l.array; out->count = n; out->all.resize(n);
    if (!peek(out->items, out->all.data(), n * 8ull)) return false;
    for (u64 p : out->all) if (!p || (p & 7)) return false;
    return true;
}
struct Fields { u64 q0; u32 key, pad; u64 q10, q18, q20; u32 label, pad2; };
static bool pointer(u64 a) { return a >= 0x10000 && a < 0x7FFFFFFFFFFFULL && !(a & 7); }
static bool like_outfit(const Fields& f) { return pointer(f.q0) && pointer(f.q10) && pointer(f.q20) && f.key; }
struct Saved { u32 slot, key; u64 q8, q10; };
static Saved as_saved(const Fields& f) { Saved s; memcpy(&s, &f, sizeof s); return s; }
static bool like_saved(const Fields& f) { Saved s = as_saved(f); return !like_outfit(f) && s.slot && s.key && pointer(s.q8) && pointer(s.q10); }
// The outfits of the list; the other items (clothes worn and not saved, the story's own outfit) are left out. Empty: this is not such a list.
// saved = false: only those of the first kind, whose fields are easier to tell from anything else.
static std::vector<Outfit> outfits(const List& li, const Layout& l, Fields* owner, bool saved = true) {
    std::vector<Fields> f(li.count); std::vector<char> ok(li.count);  // f: what the item belongs to, in the fields of the first kind
    std::vector<Outfit> all(li.count), r;
    for (int i = 0; i < li.count; i++) {
        if (!get(li.all[i] + l.object, &f[i])) continue;
        if (like_outfit(f[i])) { ok[i] = 1; all[i] = {li.all[i], f[i].key, f[i].label, i, 0, 0}; }
        else if (saved && like_saved(f[i])) { Saved s = as_saved(f[i]); ok[i] = 1; all[i] = {li.all[i], s.key, 0, i, s.slot, 0}; f[i] = {s.q8, s.key, 0, s.q10, 0, 0, 0, 0}; }
    }
    auto same = [&](int i, int j) { return f[i].q0 == f[j].q0 && f[i].q10 == f[j].q10 && (!f[i].q18 || !f[j].q18 || f[i].q18 == f[j].q18); };
    int best = -1, most = 0;
    for (int i = 0; i < li.count; i++) if (ok[i]) { int n = 0; for (int j = 0; j < li.count; j++) n += ok[j] && same(i, j); if (n > most || (n == most && !f[best].q18 && f[i].q18)) { most = n; best = i; } }
    if (most < 2) return r;
    for (int i = 0; i < li.count; i++) if (ok[i] && same(best, i)) r.push_back(all[i]);
    for (size_t i = 0; i < r.size(); i++) for (size_t j = 0; j < i; j++) if (r[i].key == r[j].key) return {};
    if (owner) *owner = f[best];
    return r;
}
// As read in the game on 24 December 2026: every object starts with its type; an array has its type, its length, two more numbers and the type of its items.
static const Layout GAME = {8, 40};
static bool game_layout(u64 list) {
    List li; int length; Fields f; if (!read_list(list, GAME, &li) || !get(li.items - GAME.array + 8, &length) || length < li.count || length > 4096) return false;
    for (u64 p : li.all) if (!get(p + GAME.object, &f.q0)) return false;
    return true;
}
static bool find_layout(u64 list, Layout* l) {  // false if none fits, or more than one
    if (game_layout(list)) { *l = GAME; return true; }
    int found = 0; Layout at = {0, 0};
    for (int o = 0; o <= 24; o += 8) for (int a = 0; a <= 32; a += 8) {
        Layout t = {o, a}; List li; if (!read_list(list, t, &li) || outfits(li, t, 0, false).size() < 2) continue;
        // an array that starts one item early or late also looks right, except for one item: all must be objects with fields
        bool all = true; for (u64 p : li.all) { Fields f; all &= get(p + o, &f); }
        size_t n = outfits(li, t, 0, false).size(); static size_t best; if (!found) best = 0;
        if (!all) continue;
        if (n > best) { best = n; at = t; found = 1; } else if (n == best) found++;
    }
    if (found == 1) *l = at; return found == 1;
}

// ---- order ----
static int compare_names(const std::string& a, const std::string& b) {  // as the player's Windows sorts: accents, "2" before "10"
    wchar_t x[256], y[256]; int n = MultiByteToWideChar(CP_UTF8, 0, a.data(), (int)a.size(), x, 256), m = MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), y, 256);
    int r = CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS, x, n, y, m, 0, 0, 0); return r ? r - 2 : 0;
}
// The name the wheel shows. "" if not known. The label of an outfit of the first kind may not be a text: its key is then tried.
static std::string name_of(const Outfit& o, const std::map<u32, std::string>& names) {
    auto n = names.find(o.label); std::string s = n == names.end() ? "" : n->second;
    if (s.empty() && !o.slot && (n = names.find(o.key)) != names.end()) s = n->second;
    return s.empty() || !o.number ? s : s + " " + std::to_string(o.number);
}
// `trunk`: the keys in the order of the trunk. Outfits without a name, or never worn, come last even when reversed.
static void order(std::vector<Outfit>& v, Sort sort, bool reverse, const std::vector<u32>& trunk, const std::map<u32, std::string>& names, const History& past) {
    struct Row { Outfit o; int rank; bool last; std::string name; u32 when; };
    std::vector<Row> rows;
    for (const Outfit& o : v) {
        Row r = {o, (int)(std::find(trunk.begin(), trunk.end(), o.key) - trunk.begin()), false, "", 0};
        if (sort == NAME) { r.name = name_of(o, names); r.last = r.name.empty(); }
        if (sort == ADDED || sort == WORN) { auto p = past.find(o.key); if (p != past.end()) r.when = sort == ADDED ? p->second.added : p->second.worn; r.last = !r.when; }
        rows.push_back(r);
    }
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
        if (a.last != b.last) return b.last;
        int c = 0;
        if (!a.last) c = sort == NAME ? compare_names(a.name, b.name) : sort == ADDED ? (a.when > b.when) - (a.when < b.when) : sort == WORN ? (a.when < b.when) - (a.when > b.when) : 0;  // worn: most recent first
        if (!c && sort == TRUNK) c = (a.rank > b.rank) - (a.rank < b.rank);
        if (c) return reverse ? c > 0 : c < 0;
        return a.rank < b.rank;
    });
    for (size_t i = 0; i < v.size(); i++) v[i] = rows[i].o;
}
// Puts the outfits in this order in the places outfits already have, and keeps the selection on the same item. The array keeps the same objects.
static bool place(const List& li, const std::vector<Outfit>& sorted, int* selected) {
    std::vector<u64> now = li.all; std::vector<int> places; for (const Outfit& o : sorted) places.push_back(o.place);
    std::sort(places.begin(), places.end());
    for (size_t i = 0; i < sorted.size(); i++) now[places[i]] = sorted[i].at;
    if (now == li.all) return false;
    u64 on = *selected >= 0 && *selected < li.count ? li.all[*selected] : 0;
    for (int i = 0; i < li.count; i++) if (now[i] != li.all[i]) ((volatile u64*)li.items)[i] = now[i];
    if (on) *selected = (int)(std::find(now.begin(), now.end(), on) - now.begin());
    return true;
}

// ---- history ----
// Called with the trunk as the game lists it. An outfit taken out and put back counts as added again, but only if most of the
// others are still there: otherwise this is another trunk.
static bool note(History& h, u32* clock, const std::vector<u32>& trunk, u32 worn, u32* last_worn) {
    bool changed = false; size_t known = 0, here = 0;
    for (auto& p : h) if (!p.second.gone) { known++; here += std::find(trunk.begin(), trunk.end(), p.first) != trunk.end(); }
    if (here * 2 >= known) for (auto& p : h) if (!p.second.gone && std::find(trunk.begin(), trunk.end(), p.first) == trunk.end()) p.second.gone = changed = true;
    for (u32 k : trunk) { auto p = h.find(k); if (p == h.end() || p->second.gone) { u32 w = p == h.end() ? 0 : p->second.worn; h[k] = {++*clock, w, false}; changed = true; } }
    if (worn && worn != *last_worn && h.count(worn)) { h[worn].worn = ++*clock; *last_worn = worn; changed = true; }
    return changed;
}

// ---- the wheel ----
// The list goes into the wheel's own list for the fourth direction, item by item. The wheel shows only the selected outfit and reads the next one
// from there, so that list can be put in another order while the wheel is open.
struct Wheel { u64 at, source, list, slot; Fields owner; };
static bool read_wheel(u64 w, const Layout& l, const Fields& owner, Wheel* out) {
    const int o = l.object; u64 src, cats, list, arr, slot, own; int n;
    if ((w & 7) || !get(w + o + 0x38, &src) || (src & 7)) return false;
    if (!get(src + o + 0x18, &own) || own != owner.q0 || !get(src + o + 0x10, &own) || own != owner.q10 || !get(src + o + 8, &own) || (owner.q18 && own != owner.q18)) return false;
    if (!get(w + o + 0x58, &cats) || !get(cats + o + 8, &list) || !get(list + o, &arr) || !get(list + o + 8, &n) || n < 4 || n > 32) return false;
    if (!get(arr + l.array + 24, &slot) || !get(slot + o, &list)) return false;
    *out = {w, src, list, slot, owner}; return true;
}
static const int OUTFITS = 3;
// The direction the player is on, 0 to 6; -1 if not known.
static int direction(const Wheel& w, const Layout& l) { u64 root; int n; return get(w.at + l.object, &root) && !(root & 7) && get(root + l.object + 0xF4, &n) && n >= 0 && n < 7 ? n : -1; }
static bool find_wheel(u64 stack, const Layout& l, const Fields& owner, Wheel* out) {  // the wheel's own function called ours: it is near on the stack
    for (int d = 0; d < 0x1000; d += 8) for (int s = 0; s < (d ? 2 : 1); s++) { u64 w; if (get((stack & ~7ULL) + (s ? d : -d), &w) && read_wheel(w, l, owner, out)) return true; }
    return false;
}
