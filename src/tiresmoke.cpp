// TireSmoke: coloured tyre smoke, per car, recoloured while the game runs with no file of its replaced. Your cars get
// theirs from the Tire Smoke Kit (kit.h) and Paint Car (paint.h); some Drivatars get a random one.
//
// Each car's smoke goes through UpdateTyreSmokeMatrix (game+0x13B8540: rcx the car's presentation, r9 a pointer to its
// particle system's handle), which tells whose a particle system is. The game turns each emitter's colour gradient into
// a table of linear RGBA. A particle's colour (particle +0x70) is looked up in it when it's made (0x195CB10), and again
// each frame in the emitter's update (0x129C6F0, inline, written at 0x129EB7F; for emitters with random colours only the
// alpha is). The emitter's particle system is at emitter+0x40. Just after those, the colour of a coloured car's particles
// is replaced, keeping its brightness and alpha (the fade).
//
// Tried in game, no effect: the overrides block's colour (particle system +0x2E0, +0x140/+0x150), and the gradients of
// the particle library in memory (the tables are made from them as it loads).
//
// Commands (fh2mod TireSmoke <command>): all <r> <g> <b>, mine <r> <g> <b> and off for trying colours without the kit;
// list, status; reroll.
#include "kit.h"
#include "paint.h"
#include "tiresmoke_l10n.inc"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iterator>

namespace {

constexpr uintptr_t kSmokeUpdate   = 0x13B8585;   // just past its prolog (which can't be hooked): rcx, r9 still as passed
constexpr uintptr_t kWheelLoop     = 0x2AB638;    // a car's wheels, one by one: r9 the same handle, [rsp+0x60] which wheel
constexpr uintptr_t kCarUpdate     = 0x2A9436;    // rbx: the car being updated
constexpr uintptr_t kCarId         = 0x118;       // in it: its Data_Car id
constexpr uintptr_t kCarKind       = 0x4D08;      // in it: 0 for the player's, 1 for a Drivatar's
constexpr uintptr_t kCarShown      = 0x4D38;      // in it: its presentation, or a deferred one with it at +8
constexpr uintptr_t kProxyVtable   = 0x2EBEF68;
constexpr uintptr_t kCarVtables[2] = {0x2EC1450, 0x2EC2B70};

const FH2ModApi* g_api = nullptr;
FH2Mod* g_mod          = nullptr;
uintptr_t g_base       = 0;
wchar_t g_ini[MAX_PATH];
float g_linear[256];     // sRGB byte -> linear

std::atomic<bool> g_enabled{true};
std::atomic<int> g_chance{50};           // of a Drivatar having coloured smoke, in percent
std::atomic<int> g_try_mine{-2}, g_try_all{-2};   // the test commands' colours; -2: none

using paint::get;

// ---- Whose smoke is which colour -------------------------------------------------------------------------------

// Drivatars: a die is rolled when the game first updates one, and its colour stays for as long as the game keeps
// updating that car (its car objects are used again for others). As Underglow does.
struct Drivatar { uintptr_t car = 0, shown = 0; int id = 0; uint64_t seen = 0; int colour = -1; };
Drivatar g_drivatars[64];
SRWLOCK g_drivatars_lock = SRWLOCK_INIT;
std::atomic<uintptr_t> g_player{0};      // the player's car's presentation
std::atomic<int> g_player_id{0};
uint32_t g_rolls = 0;

float dice(uint32_t x) {   // 0 to 1
    x ^= x >> 16, x *= 0x7FEB352Du, x ^= x >> 15, x *= 0x846CA68Bu, x ^= x >> 16;
    return static_cast<float>(x >> 8) / 16777216.f;
}
int random_colour(uint32_t seed) {   // any hue, always strong
    const float h = dice(seed) * 6, s = 0.75f + 0.25f * dice(seed + 1);
    int c = 0;
    for (const float k : {5.f, 3.f, 1.f}) {
        const float m = std::fmod(k + h, 6.f), v = 1 - s * std::clamp(std::min(m, 4 - m), 0.f, 1.f);
        c = c << 8 | static_cast<int>(v * 255 + 0.5f);
    }
    return c;
}

void on_car(FH2Context* c, void*) {
    uint32_t kind = 9;
    uintptr_t p = 0, vt = 0;
    if (!get(c->rbx + kCarKind, kind) || kind > 1 || !get(c->rbx + kCarShown, p) || !get(p, vt)) return;
    if (vt == g_base + kProxyVtable && (!get(p + 8, p) || !get(p, vt))) return;
    if (vt != g_base + kCarVtables[0] && vt != g_base + kCarVtables[1]) return;
    int id = 0;
    if (!get(c->rbx + kCarId, id) || id < 0 || id >= 100000) id = 0;
    if (kind == 0) {
        const bool other = g_player.exchange(p) != p, model = id && g_player_id.exchange(id) != id;
        if (other || model) kit::mark_dirty();   // another car, maybe of the same model: which of yours, at the next database queries
        return;
    }
    if (!TryAcquireSRWLockExclusive(&g_drivatars_lock)) return;   // the next update will do
    const uint64_t now = GetTickCount64();
    Drivatar *d = nullptr, *oldest = &g_drivatars[0];
    for (Drivatar& e : g_drivatars) {
        if (e.car == c->rbx) { d = &e; break; }
        if (e.seen < oldest->seen) oldest = &e;
    }
    if (!d || now - d->seen > 3000 || (id && d->id != id)) {
        if (!d) d = oldest;
        const uint32_t seed = (++g_rolls * 0x9E3779B9u) ^ static_cast<uint32_t>(now) ^ static_cast<uint32_t>(c->rbx >> 4);
        d->car = c->rbx, d->id = id, d->colour = dice(seed) * 100 < static_cast<float>(g_chance) ? random_colour(seed + 1) : -1;
    }
    d->shown = p, d->seen = now;
    ReleaseSRWLockExclusive(&g_drivatars_lock);
}

int colour_of(uintptr_t shown, int wheel) {
    if (g_try_all != -2) return g_try_all;
    if (shown == g_player) return g_try_mine != -2 ? g_try_mine.load() : g_enabled ? static_cast<int>(kit::colour(g_player_id, wheel)) : -1;
    if (!g_enabled) return -1;
    int c = -1;
    AcquireSRWLockShared(&g_drivatars_lock);
    for (const Drivatar& d : g_drivatars)
        if (d.shown == shown && GetTickCount64() - d.seen < 3000) c = d.colour;
    ReleaseSRWLockShared(&g_drivatars_lock);
    return c;
}

// ---- The particle systems that are tyre smoke, and their colours: a hash table, as every particle asks --------------

struct System { std::atomic<uintptr_t> ps{0}, car{0}; std::atomic<uint32_t> seen{0}; std::atomic<int> colour{-1}, wheel{0}; std::atomic<bool> smoke{false}; };
constexpr unsigned kSlots = 256, kProbe = 8;
constexpr uint32_t kForgetMs = 1000;   // not updated for this long: gone, and its memory may be another effect's
System g_systems[kSlots + kProbe];
std::atomic<unsigned> g_updates{0}, g_coloured{0};
std::atomic<bool> g_any{false};        // some smoke has been coloured this session: until then the particles skip all this

System* slots(uintptr_t ps) { return &g_systems[(static_cast<uint32_t>(ps >> 4) * 2654435761u) >> 24]; }

// Dust, gravel and grass come through here too, as systems named after the surface ("Surface_Dirt..."): those stay as they
// are. Tyre smoke is "tire_smokespeed0" to 2 and a running number. The name is a std::string at +0x70.
bool is_tyre_smoke(uintptr_t ps) {
    const uint64_t* name = reinterpret_cast<const uint64_t*>(ps + 0x70);
    if (name[2] < 10) return false;
    return std::memcmp(name[3] >= 16 ? reinterpret_cast<const char*>(name[0]) : reinterpret_cast<const char*>(name), "tire_smoke", 10) == 0;
}

// Which wheel each handle is for (0 to 3: front left, front right, rear left, rear right). Only the loop that calls the
// smoke update knows, and the game often queues that call for another thread, so it's noted there, each frame. The game
// counts them clockwise: front left, front right, rear right, rear left.
struct Wheel { std::atomic<uintptr_t> handle{0}; std::atomic<uint32_t> seen{0}; std::atomic<int> wheel{0}; };
constexpr unsigned kWheelSlots = 1024;
Wheel g_wheels[kWheelSlots + kProbe];
Wheel* wheel_slots(uintptr_t h) { return &g_wheels[(static_cast<uint32_t>(h >> 4) * 2654435761u) >> 22]; }

void on_wheel(FH2Context* c, void*) {
    const uintptr_t h = *reinterpret_cast<uintptr_t*>(c->r9);
    const int wheel = *reinterpret_cast<int32_t*>(c->rsp + 0x60);
    if (!h || wheel < 0 || wheel >= kit::kWheels) return;
    Wheel *s = wheel_slots(h), *use = s;
    for (Wheel* e = s; e < s + kProbe; ++e) {
        if (e->handle == h) { use = e; break; }
        if (static_cast<int32_t>(e->seen - use->seen) < 0) use = e;
    }
    static const int kOrder[kit::kWheels] = {0, 1, 3, 2};
    use->wheel = kOrder[wheel], use->handle = h, use->seen = GetTickCount();
}
int wheel_of(uintptr_t h) {
    const Wheel* s = wheel_slots(h);
    for (const Wheel* e = s; e < s + kProbe; ++e)
        if (e->handle == h) return e->wheel;
    return 0;
}

void on_smoke(FH2Context* c, void*) {
    const uintptr_t h = *reinterpret_cast<uintptr_t*>(c->r9);
    const uintptr_t ps = h ? *reinterpret_cast<uintptr_t*>(h) : 0;
    if (!ps) return;
    ++g_updates;
    System *s = slots(ps), *use = s;
    for (System* e = s; e < s + kProbe; ++e) {
        if (e->ps == ps) { use = e; break; }
        if (static_cast<int32_t>(e->seen - use->seen) < 0) use = e;   // else the one unseen the longest
    }
    const bool smoke = is_tyre_smoke(ps);
    const int wheel = wheel_of(h);
    const int colour = smoke ? colour_of(c->rcx, wheel) : -1;
    if (use->ps != ps) use->colour = -1;
    use->car = c->rcx, use->smoke = smoke, use->wheel = wheel, use->ps = ps, use->colour = colour, use->seen = GetTickCount();
    if (colour >= 0) g_any = true;
}

void recolour(uintptr_t emitter, float* rgba) {
    if (!g_any) return;
    const uintptr_t ps = *reinterpret_cast<uintptr_t*>(emitter + 0x40);
    if (!ps) return;
    const System* s = slots(ps);
    for (const System* e = s; e < s + kProbe; ++e) {
        if (e->ps != ps) continue;
        const int c = e->colour;
        if (c < 0 || GetTickCount() - e->seen > kForgetMs) return;
        const float bright = std::max({rgba[0], rgba[1], rgba[2]});
        for (int i = 0; i < 3; ++i) rgba[i] = g_linear[c >> (16 - 8 * i) & 255] * bright;
        g_coloured.fetch_add(1, std::memory_order_relaxed);
        return;
    }
}
void on_lookup_rdi(FH2Context* c, void*) { recolour(c->rdi, reinterpret_cast<float*>(c->rbp - 0x30)); }
void on_lookup_rsi(FH2Context* c, void*) { recolour(c->rsi, reinterpret_cast<float*>(c->rbp + 0x40)); }

void on_frame(FH2Context* c, void*) {
    if (static_cast<uint8_t>(c->r13)) return;   // only the alpha was looked up: the colour is still the one set when made
    recolour(c->rsi, reinterpret_cast<float*>(c->r8 + 0x70));
}

struct Site { const char* name; uintptr_t at; uint8_t code[7]; FH2InstructionFn fn; };
const Site kSites[] = {
    {"Tyre smoke update", kSmokeUpdate, {0x4D, 0x8B, 0xE1, 0x4D, 0x8B, 0x29, 0x4D}, on_smoke},
    {"Which wheel", kWheelLoop, {0x48, 0x8D, 0x95, 0x50, 0x03, 0x00, 0x00}, on_wheel},
    {"Cars", kCarUpdate, {}, on_car},   // other mods hook it too: not checked, the platform shares it
    {"Particle colour (each frame)", 0x129EB85, {0x48, 0x8B, 0x05, 0x24, 0xBC, 0x3D, 0x02}, on_frame},
    {"Particle colour (made, trail)", 0x12879B8, {0x48, 0x8B, 0x47, 0x08, 0x80, 0xB8, 0x44}, on_lookup_rdi},
    {"Particle colour (made)", 0x12870CA, {0x48, 0x8B, 0x0D, 0xDF, 0x36, 0x3F, 0x02}, on_lookup_rdi},
    {"Particle colour (made, light)", 0x1286651, {0x48, 0x8B, 0x4E, 0x08, 0x48, 0x81, 0xC1}, on_lookup_rsi},
};

int parse_rgb(const char* args) {
    float v[3];
    if (std::sscanf(args, "%f %f %f", v, v + 1, v + 2) != 3) return -2;
    int c = 0;
    for (const float f : v) c = c << 8 | static_cast<int>(std::clamp(f, 0.f, 1.f) * 255 + 0.5f);
    return c;
}

void cmd(void* user, const char*, const char* args, char* reply, size_t n) {
    const char what = *static_cast<const char*>(user);
    if (what == 'a' || what == 'm') {
        const int c = parse_rgb(args);
        if (c == -2) return void(std::snprintf(reply, n, "error: three numbers, 0 to 1"));
        (what == 'a' ? g_try_all : g_try_mine) = c;
        std::snprintf(reply, n, "%s smoke: #%06X, until 'off'", what == 'a' ? "every car's" : "your car's", static_cast<unsigned>(c));
    } else if (what == 'o') {
        g_try_all = g_try_mine = -2;
        std::snprintf(reply, n, "back to each car's own smoke");
    } else if (what == 'r') {
        AcquireSRWLockExclusive(&g_drivatars_lock);
        for (Drivatar& d : g_drivatars) d = {};
        ReleaseSRWLockExclusive(&g_drivatars_lock);
        std::snprintf(reply, n, "new dice for the Drivatars");
    } else if (what == 'l') {
        size_t at = 0;
        for (const System& e : g_systems)
            if (e.ps && GetTickCount() - e.seen <= kForgetMs && at + 80 < n) {
                const char* whose = e.car == g_player ? "yours" : "another car's";
                AcquireSRWLockShared(&g_drivatars_lock);
                for (const Drivatar& d : g_drivatars) if (d.shown == e.car && GetTickCount64() - d.seen < 3000) whose = d.colour >= 0 ? "a lucky Drivatar's" : "a Drivatar's";
                ReleaseSRWLockShared(&g_drivatars_lock);
                at += static_cast<size_t>(std::snprintf(reply + at, n - at, "%s: %s %s #%X; ", whose, kit::kWheelKeys[e.wheel], e.smoke ? "smoke" : "dust", static_cast<unsigned>(e.colour)));
            }
        if (!at) std::snprintf(reply, n, "none");
    } else {
        int cars = 0, lucky = 0, mine = 0, others = 0, others_coloured = 0;
        char list[200] = "";
        const uint64_t now = GetTickCount64();
        AcquireSRWLockShared(&g_drivatars_lock);
        for (const Drivatar& d : g_drivatars) {
            if (!d.car || now - d.seen > 3000) continue;
            ++cars;
            if (d.colour < 0) continue;
            ++lucky;
            const size_t at = std::strlen(list);
            std::snprintf(list + at, sizeof list - at, " #%06X", static_cast<unsigned>(d.colour));
        }
        ReleaseSRWLockShared(&g_drivatars_lock);
        for (const System& s : g_systems) {
            if (!s.ps || GetTickCount() - s.seen > kForgetMs) continue;
            if (s.car == g_player) ++mine;
            else ++others, others_coloured += s.colour >= 0;
        }
        char own[80] = "", one[16];
        for (int i = 0; i < kit::kWheels; ++i) std::snprintf(own + std::strlen(own), sizeof own - std::strlen(own), i ? " %s" : "%s", kit::colour_text(kit::colour(g_player_id, i), one));
        std::snprintf(reply, n, "your car %d (garage id %ld): kit %s, smoke %s; Drivatars: %d, %d coloured%s; smoke systems: %d yours, %d others' (%d coloured); since last asked: %u smoke updates, %u particle colours", g_player_id.load(),
                      static_cast<long>(kit::g_active_garage), kit::fitted() ? "fitted" : "not fitted", own, cars, lucky, list, mine, others, others_coloured, g_updates.exchange(0), g_coloured.exchange(0));
    }
    g_api->log(g_mod, reply);
}

// ---- Settings (Pause > MODS > YOUR MODS), kept in TireSmoke.ini ---------------------------------------------------

void save(const wchar_t* key, int v) { WritePrivateProfileStringW(L"TireSmoke", key, std::to_wstring(v).c_str(), g_ini); }

void add_settings() {
    FH2Setting s{};
    s.size = sizeof s;
    s.key = "Enabled";
    // L10N: the switch for all coloured smoke
    s.label = FH2_TR(g_api, g_mod, "row.Enabled.label", "Colored Tire Smoke");
    s.description = FH2_TR(g_api, g_mod, "row.Enabled.description", "Cars with the Tire Smoke Kit (Garage > Upgrades > Tires and Rims) have colored tire smoke. Pick the color in Paint Car > Tire Smoke Color, for all wheels or each one.");
    s.value = g_enabled;
    s.on_change = [](void*, const char*, int v) { g_enabled = v != 0, save(L"Enabled", v != 0); };
    g_api->add_setting(g_mod, &s);
    FH2Setting d{};
    d.size = sizeof d;
    d.key = "DrivatarChance";
    // L10N(slider-label): the chance of coloured smoke for each Drivatar, 0 to 100 %
    d.label = FH2_TR(g_api, g_mod, "row.DrivatarChance.label", "Drivatars with Colored Smoke");
    d.description = FH2_TR(g_api, g_mod, "row.DrivatarChance.description", "How many Drivatars, in percent, have tire smoke of a random color. 0: none. Counts for Drivatars you meet from now on.");
    d.kind = FH2_SETTING_SLIDER;
    d.min = 0, d.max = 100, d.step = 5, d.slider_value = static_cast<float>(g_chance);
    d.on_slide = [](void*, const char*, float v) { g_chance = static_cast<int>(v + 0.5f), save(L"DrivatarChance", g_chance); };
    g_api->add_setting(g_mod, &d);
}

// <azimuth>\data\titles\1A96545B\TireSmoke\<player-N>\TireSmokeGarage.json, for the player-N saved last: beside the
// game's saves, not in their folder (Azimuth checks the hashes of what's in there).
std::wstring garage_file() {
    const std::wstring title = std::wstring(g_api->azimuth_dir) + L"\\data\\titles\\1A96545B";
    std::wstring player = L"player-1";
    FILETIME newest{};
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((title + L"\\saves\\player-*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && CompareFileTime(&fd.ftLastWriteTime, &newest) > 0) newest = fd.ftLastWriteTime, player = fd.cFileName;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    return title + L"\\TireSmoke\\" + player + L"\\TireSmokeGarage.json";
}

DWORD WINAPI start(LPVOID) {
    g_base = reinterpret_cast<uintptr_t>(g_api->wait_for_code(0xFFFFFFFFu));
    if (!g_base) return 0;
    kit::g_game = reinterpret_cast<unsigned char*>(g_base);
    char line[160];
    for (const Site& s : kSites) {
        uint8_t got[7];
        if (s.code[0] && (!get(g_base + s.at, got) || std::memcmp(got, s.code, sizeof got) != 0)) {
            std::snprintf(line, sizeof line, "%s: the game's code isn't as expected; nothing is recoloured", s.name);
            return g_api->log(g_mod, line), 0;
        }
    }
    FH2Hook* hooks[std::size(kSites)];
    int n = 0;
    for (const Site& s : kSites)
        if (!(hooks[n++] = g_api->hook_instruction(g_mod, s.name, reinterpret_cast<void*>(g_base + s.at), s.fn, nullptr))) return g_api->log(g_mod, "a hook was refused; nothing is recoloured"), 0;
    for (FH2Hook* h : hooks) g_api->enable_hooks(g_mod, h);
    paint::install();
    return 0;
}

} // namespace

FH2MOD_EXPORT int fh2mod_init(const FH2ModApi* api) {
    if (api->api_version < 9) return 1;
    g_api = api;
    FH2ModInfo info{};
    info.size             = sizeof info;
    info.name             = "TireSmoke";
    info.version          = TIRESMOKE_VERSION;
    info.github_repo      = "qiangqiang101/FH2-TireSmoke";
    info.platform_version = FH2MOD_PLATFORM_VERSION;
    info.check_updates    = 1;
    info.description      = FH2_TR_DESCRIPTION("Colored tire smoke: fit the Tire Smoke Kit in the garage and pick the color in Paint Car. Some Drivatars have it too.");
    g_mod                 = api->register_mod(&info);
    if (!g_mod) return 1;
    FH2_ADD_TRANSLATIONS(api, g_mod, tiresmoke_translations);
    for (int i = 0; i < 256; ++i) g_linear[i] = std::pow(static_cast<float>(i) / 255.f, 2.2f);
    std::swprintf(g_ini, std::size(g_ini), L"%ls\\fh2-mods\\TireSmoke.ini", api->azimuth_dir);
    g_enabled = GetPrivateProfileIntW(L"TireSmoke", L"Enabled", 1, g_ini) != 0;
    g_chance  = std::clamp(static_cast<int>(GetPrivateProfileIntW(L"TireSmoke", L"DrivatarChance", 50, g_ini)), 0, 100);
    save(L"Enabled", g_enabled), save(L"DrivatarChance", g_chance);
    add_settings();
    static const char* const kCmds[][2] = {{"all", "<r> <g> <b>: try a colour on every car's smoke"}, {"mine", "<r> <g> <b>: try a colour on your car's smoke"},
                                           {"off", "stop trying colours"}, {"reroll", "new dice for the Drivatars"}, {"list", "the smoke's particle systems"}, {"status", "your car's kit, the Drivatars, what's recoloured"}};
    for (auto& c : kCmds) api->add_command(g_mod, c[0], c[1], cmd, const_cast<char*>(c[0]));
    if (!kit::init(api, g_mod, g_ini, garage_file().c_str())) api->log(g_mod, "the Tire Smoke Kit couldn't be set up");
    if (HANDLE t = CreateThread(nullptr, 0, start, nullptr, 0, nullptr)) CloseHandle(t);
    return 0;
}
