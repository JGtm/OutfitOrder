// The weapons of the wheels, on foot and at the trunk, keep their place, or are sorted.
//
// Both wheels are filled in the order in which one native hands out the weapons of the character, by rank: INVENTORY_GET_CHILDREN_IN_SLOT_ITEM
// (inventory, holder, slot, rank, record). Asked for rank 0, the mod reads them all and decides the order; then each rank gets the weapon that
// belongs there. The game goes through all the ranks each time, so it gets the same weapons. Nothing is written in the inventory.
// Other mods hook the start of that native (ExtendedShops) and the start of the function it calls (Special Weapons Buyable), and VISE takes one hook
// per place. So the mod takes the call between the two: theirs still run, whoever comes first.
#pragma once
static const u64 R_CALL = 0x3E8A168, R_BACK = R_CALL + 5, R_READER = 0x3EA8280;  // the call, what follows it, the function called
static const u8 S_CALL[15] = {0xE8,0x13,0xE1,0x01,0x00,0x48,0x8B,0x4E,0x08,0x0F,0xB6,0xC0,0x48,0x89,0x01};
static const u64 N_PED = 0x6471F11FF69D8A77ULL, N_INVENTORY = 0x5C09919CEC2DCB5DULL, N_HAND = 0x465FE2ABC5781BB4ULL;  // the character, its inventory, the weapon in its hand
static const u32 SLOT_WEAPONS = 0x7A78C04D, UNARMED = 0x5595784F; static const int MAX_WEAPONS = 128;
static const struct { u32 weapon; const char* name; } NAMES[] = {  // brands, for when the game does not hand out its own text. From the weapon list in VISE's documentation
    {0x63701876, "Duke 1922"}, {0x29EB8AE0, "Fairview Kalinga .50"}, {0xB46F4EFE, "Girardi ES18"},
    {0x362C337E, "Girardi ES9"}, {0x5875B5DC, "Klose K17"}, {0x58A6DAA2, "Klose K17 MCD"},
    {0x9FCAD864, "Schlamm DRX"}, {0x63900E61, "Duke Mustang .357"}, {0x796A1F2A, "Hawk & Little Morgan"},
    {0xA96D4140, "Scorpio Akulus"}, {0x40C2BFB8, "Wortham WCR1"}, {0x78F78BAD, "AdB PD-90"},
    {0x5EA6E528, "BZI Vatra"}, {0x3B209582, "Deever Tech DSG"}, {0x9B877501, "Vom Feuer VF5"},
    {0xEDDA1BF8, "Vom Feuer VF5C"}, {0x241C85A2, "Wortham W-10"}, {0x817F229B, "Zhang Wu Type 9"},
    {0x73C0E6BD, "Fortune & Son Gorse 425"}, {0xF238661C, "Fortune & Son Moreland 850"}, {0x2E40179C, "Girardi AZ1200"},
    {0xA4C51AAE, "Girardi Super400"}, {0x8A47693C, "Goodwin Comshot 12"}, {0x62315124, "Kozlov KVGA-12"},
    {0x6EE185AC, "Mason & Keen Longshot"}, {0xDD26FA33, "Mason & Keen Shortstraw"}, {0xD20C3144, "AdB FRA"},
    {0x298D4E30, "Duke 556"}, {0x1CDD313E, "Hillinger Heathen"}, {0x01B42DD9, "Kozlov Hind"},
    {0x5DD5E66D, "Kozlov KZ-59"}, {0xB371B958, "Vom Feuer VF-G1"}, {0xE685E32F, "Hawk & Little Mediator"},
    {0xACBF3E81, "Hillinger M306"}, {0x77080F3E, "Wortham W-14"}, {0xF6F083A9, "Fairview FF-50"},
    {0x2F824957, "Fairview FF-SR"}, {0xD1882243, "AdB M350"}, {0x7115D13A, "Deever Tech GLR40"},
    {0x1FEF3CBD, "Hauners H-AT"}, {0x9A605B86, "Hillinger Boomer"}, {0xCECD88AB, "Arras Flasher"},
    {0xF591E1D5, "Coil Shocker"}, {0x665A20B5, "Basketball"}, {0x7B806ACE, "Tennis Racket"},
    {0xC35C9BF1, "Volleyball"}, {0x9B1C613C, "Binoculars"}, {0xA6023444, "Camera"},
    {0xCCCA787D, "Fishing Rod"}, {0xEBA4BBDE, "Flashlight"}, {0xA2FB1CAE, "Gas Can"},
    {0xD17E2826, "Metal Detector"},
    {0xA0F6D6A7, "Scorpio Nipper .38"}, {0xB0942FB7, "Hawk & Little .38"}, {0x42A2194A, "Schlamm DW-9"},
    {0x3A7F4DE1, "Shrewsbury Drifter"}, {0xF6A49C8C, "Shrewsbury Hobo"}, {0x218CBD7D, "Girardi Verro"},
    {0x5694B416, "Wortham W-22"}, {0xCF339C0D, "Hillinger M306 TMR"}, {0x13A8DC79, "Fortune & Son Laird 350"},
    {0x3DB03763, "Shrewsbury SM-69"}, {0xC4E9D4ED, "Shrewsbury SMS-01"}, {0xF2FB85F4, "Goodwin LMG 6"},
    {0x5DDF8E20, "Hauners H-AT (Homing)"},
};
struct Record { u64 guid[2]; u32 item; u8 rest[44]; };  // as the native fills it: 64 bytes
static_assert(sizeof(Record) == 64, "inventory record");
typedef u8 (*Reader)(u32 inventory, const u64* holder, u32 slot, int rank, Record* out);
static Reader g_rank = 0; extern "C" u64 g_rank_back = 0; extern "C" void rank_call(); static vise_handle_t g_rank_hook = {0, 0}; static bool g_ranked = false, g_weapons_off = false;  // off: the hook was refused for good
static u32 g_inventory = 0;  // of the character being played; 0: not known

static std::string weapon_name(u32 item) {
    auto l = g_item_label.find(item); if (l != g_item_label.end()) { auto n = g_names.find(l->second); if (n != g_names.end() && !n->second.empty()) return n->second; }
    for (auto& n : NAMES) if (n.weapon == item) return n.name;
    return "";
}
// The ranks of the game, in the order wanted. Two of the same weapon stay in the game's order; bare hands come first when sorting; without a name or never used: last.
static std::vector<int> weapon_order(const std::vector<u32>& items, WeaponSort sort, const std::map<u32, Weapon>& past) {
    struct Row { int at, group; std::string name; u32 when; }; std::vector<Row> rows; std::vector<int> r;
    for (size_t i = 0; i < items.size(); i++) {
        Row w = {(int)i, 1, "", 0}; auto p = past.find(items[i]); const Weapon known = p == past.end() ? Weapon{0, 0} : p->second;
        if (sort == W_FIXED) w.when = known.first;
        if (sort == W_NAME) { w.name = weapon_name(items[i]); if (w.name.empty()) w.group = 2; }
        if (sort == W_USED) { w.when = ~known.used; if (!known.used) w.group = 2; }
        if (sort != W_FIXED && items[i] == UNARMED) w.group = 0;
        rows.push_back(w);
    }
    if (sort != W_GAME) std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.group != b.group) return a.group < b.group; if (a.when != b.when) return a.when < b.when; return a.group == 1 && compare_names(a.name, b.name) < 0; });
    for (const Row& w : rows) r.push_back(w.at); return r;
}
// The order for the list being read. By thread: asking for rank 0 decides it, the next ranks follow it.
struct Ranks { u64 inventory, holder[2]; int count; u8 at[MAX_WEAPONS]; };
static thread_local Ranks t_ranks;
static void decide(u32 inventory, const u64* holder, Ranks* out) {
    if (!peek((u64)holder, out->holder, sizeof out->holder)) return;
    static Record all[MAX_WEAPONS]; int n = 0;  // under the lock
    for (; n < MAX_WEAPONS; n++) { memset(&all[n], 0, sizeof all[n]); if (!g_rank(inventory, holder, SLOT_WEAPONS, n, &all[n])) break; }
    if (n < 2 || n == MAX_WEAPONS) return;  // nothing to sort, or not as expected
    std::vector<u32> items; for (int i = 0; i < n; i++) items.push_back(all[i].item);
    auto& past = g_weapons[g_who]; for (u32 w : items) if (w && !past.count(w)) { past[w] = {++g_clock, 0}; g_save = true; }
    for (u32 w : items) if (w && !g_item_label.count(w)) ask_item(w);
    const WeaponSort sort = g_weapon_sort[who()]; const std::vector<int> r = weapon_order(items, sort, past);
    for (int i = 0; i < n; i++) out->at[i] = (u8)r[i];
    out->inventory = inventory; out->count = n;
    static u64 last = 0; static int told = 0; u64 id = fnv((const u8*)items.data(), n * 4) ^ fnv(out->at, n) * 31 ^ g_who ^ sort;
    if (id != last && told < 40) { last = id; told++; say("weapons: %d, %s, %s", n, WHO[who()], WEAPON_WORDS[sort]); for (int i : r) say("  %08X \"%s\" (%d in the game)", items[i], weapon_name(items[i]).c_str(), i); }
}
static bool safe_decide(u32 inventory, const u64* holder, Ranks* out) { __try { decide(inventory, holder, out); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { out->count = 0; static int n = 0; if (n++ < 5) say("weapons: error in the list"); return false; } }
extern "C" u8 my_rank(u32 inventory, const u64* holder, u32 slot, int rank, Record* out) {
    if (slot != SLOT_WEAPONS || rank < 0) return g_rank(inventory, holder, slot, rank, out);
    Ranks& t = t_ranks;
    if (!rank) {
        t.count = 0;  // the game's order, unless decided here
        if (TryAcquireSRWLockExclusive(&g_lock)) {  // never waits: the tick asks the game things while it has the lock
            if (g_host && who() < 2 && g_inventory && inventory == g_inventory) safe_decide(inventory, holder, &t);
            ReleaseSRWLockExclusive(&g_lock);
        }
    }
    u64 now[2]; const bool ours = rank < t.count && inventory == t.inventory && peek((u64)holder, now, sizeof now) && !memcmp(now, t.holder, sizeof now);
    return g_rank(inventory, holder, slot, ours ? t.at[rank] : rank, out);
}
static void weapons_tick() {  // game thread, under the lock
    u64 ped[2] = {}, r[2] = {}, hand = 0; g_inventory = 0;
    if (!g_ranked || who() > 1 || !native2(N_PED, {}, ped) || (!ped[0] && !ped[1])) return;
    if (native2(N_INVENTORY, {ped[0], ped[1]}, r) && (u32)r[0] != 0xFFFFFFFF) g_inventory = (u32)r[0];
    r[0] = 0; if (!native2(N_HAND, {ped[0], ped[1], (u64)&hand, 0, 0}, r) || !(r[0] & 0xFF)) return;
    static u32 last[2]; const u32 now = (u32)hand; if (!now || now == UNARMED || now == last[who()]) return;
    auto& past = g_weapons[g_who]; auto w = past.find(now); if (w == past.end()) return;  // not listed yet
    last[who()] = now; u32 newest = 0; for (auto& p : past) newest = std::max(newest, p.second.used); if (w->second.used && w->second.used == newest) return;  // already the last one used
    w->second.used = ++g_clock; g_save = true;
}
static void hook_rank() {
    static ULONGLONG next = 0; static int tries = 0; ULONGLONG now = GetTickCount64(); if (g_ranked || tries >= 30 || now < next) return; next = now + 1000; tries++;
    const vise_host_api_v1* h = g_host; if (!h) return;
    vise_target_image_info_v1 game = {}; game.size = sizeof game; if (!h->target_image || h->target_image(h->ctx, &game) != VISE_OK) { if (tries == 30) g_weapons_off = true, say("weapons: off, VISE does not say where the game is: the wheel keeps the order of the game"); return; }
    g_rank = (Reader)(game.base_address + R_READER); g_rank_back = game.base_address + R_BACK;  // before the hook: the game can call at once
    vise_hook_desc_v1 d = {}; d.size = sizeof d; d.target_rva = R_CALL; d.detour = (void*)rank_call; d.expected = S_CALL; d.expected_len = sizeof S_CALL;
    vise_status_t r = h->register_hook(h->ctx, &d, &g_rank_hook);
    if (r == VISE_OK) { g_ranked = true; say("weapons: ready"); }
    else if (r != VISE_ERR_UNAVAILABLE || tries == 30) { tries = 30; g_weapons_off = true; say("weapons: off, VISE refused the hook (%s): the wheel keeps the order of the game", vise_status_name(r)); }
}
