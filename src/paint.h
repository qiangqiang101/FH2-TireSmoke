// Paint Car > Tire Smoke Color: a tile after the game's own, there only while the driven car has the Tire Smoke Kit. It
// asks which wheels (choice.h), then opens the game's own palette, and what's picked there (Fine Tune and None too) becomes the car's smoke colour.
//
// Where the menu's code is and what it does was found by suderek's FH2-PimpMyBulbs, which adds tiles for the lights the
// same way; the code here is our own. Both mods can be installed: PimpMyBulbs adds its tiles only right after the
// game's six, so ours go in a few instructions later, whatever the count is by then.
//
// The palette is the wheels' (the game has none for smoke). While it's open for the smoke, the calls that would paint the
// wheels are taken over, so they keep their paint.
//
// A locked design (one downloaded from another player): the game's Paint Car asks to erase it first. For a car with the kit
// it opens without asking, with the tiles mods add and none of the game's, so there's nothing in it that paints the car. The
// game works on a copy of the design until it's saved, and leaving asks to save it only if it counts as changed; while the menu
// is open for a locked design, it never does, and the Save button does nothing (it would save another player's design as
// your own). So the design stays as it is, locked. The decal editor still asks.
#pragma once

#include "choice.h"
#include "kit.h"

namespace paint {

const uintptr_t kListBuilt = 0xD4D232;      // the tiles are in: rbx the last one, r15 the scene; next the page is told
const uintptr_t kTileVtable = 0x2DFA738;
const uintptr_t kMakeTile = 0xD1B8C0, kFreeItem = 0x257730, kMakeText = 0x140CF20, kMakeWideText = 0x140CFA0;
const uintptr_t kSetTitle = 0xD4B760, kSetIcon = 0xD4AED0;
const uintptr_t kSelect = 0xD3DD30;         // (scene, part, open its palette, payload)
const uintptr_t kReady = 0xD3AC88;          // the palette is up: rdi its scene
const uintptr_t kColourCopied = 0xD30CDC;   // rdi the scene: it has its own copy of the part's colour (+0x488), and builds its swatches from it next
const uintptr_t kSetColour = 0x1231130;     // (colour, red | green << 8 | blue << 16 | 0xFF << 24, layer 0, 0)
const uintptr_t kFocus = 0xD36610;          // (scene, sender): another swatch, so the car is painted with it
const uintptr_t kConfirm = 0xD36910;        // (scene)
const uintptr_t kSwatch = 0xD29360;         // (scene, out): the swatch the highlight is on
const uintptr_t kDestroy = 0xAFA1C0;        // (scene)
const uintptr_t kTuneSites[3] = {0xDCFC60, 0xD36C44, 0xD36DF1};   // Fine Tune's calls of "paint the car" (0x2F5B20): moving a slider, backing out, accepting
const uintptr_t kFreeHandle = 0x1DD1100;    // the import that ends a colour handle
const uintptr_t kTileCamera = 0xD4A49B;     // the call that turns the camera to a tile's shot, by the tile's name

const uintptr_t kDesignLockCall = 0xD2EE0F; // Paint Car's button: its call of "is the design locked" (0x1225E50)
const uintptr_t kOpenEditor = 0xD2E990;     // (page, 1 decals or 2 paint): every way into the design editor
const uintptr_t kDesignBlankCall = 0x2EF6C5; // the editor filling its copy: its call of "is it locked, so start from a blank one" (0x2E7940)
const uintptr_t kSaveDesign = 0xD50260;     // (page): the Save button, opens the page that saves the design as a file
const uintptr_t kDesignChanged = 0x2E7930;  // (car): has its design unsaved changes? Asked by leaving

const unsigned kPart = 0x54534D4B;          // our tile's part number, no part of the game's
const unsigned kWheels = 13;                // the wheels' part number
const unsigned kGameParts = 0x100;          // the game's part numbers are all below this
const char kTileName[] = "TireSmoke_Paint";

inline void *g_select, *g_focus, *g_confirm, *g_destroy, *g_tile_camera, *g_tune[3];   // the game's own

// The palette open for the smoke. All of this is on the game's UI thread.
inline uintptr_t g_scene, g_context;        // context: the car being painted, the same in the menu and in the palette
inline ULONGLONG g_opening_ms;              // our tile was chosen and the palette isn't up yet
inline bool g_tuned;                        // Fine Tune was accepted: g_tuned_to instead of the swatch it started from
inline LONG g_tuned_from, g_tuned_to;
inline int g_choice;                        // whose colour is picked: which of kit::kChoices

inline void *g_design_locked, *g_open_editor, *g_design_blank, *g_design_changed, *g_save_design;   // the game's own
inline bool g_locked_next;                  // Paint Car was let through with a locked design: the editor opens next
inline bool g_locked;                       // the editor is open, or was last, for a locked design

template <typename R, typename... A> R call(uintptr_t fn, A... a) { return reinterpret_cast<R (*)(A...)>(fn)(a...); }
template <typename T> bool get(uintptr_t at, T& v) {
    SIZE_T n = 0;
    return at > 0xFFFF && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), &v, sizeof v, &n) && n == sizeof v;
}
inline uintptr_t game(uintptr_t rva) { return reinterpret_cast<uintptr_t>(kit::g_game) + rva; }
inline bool is_code(uintptr_t p) { return p >= game(0x1000) && p < game(0x1DB4000); }
inline void release(uintptr_t item) {
    if (item && InterlockedDecrement(reinterpret_cast<volatile LONG*>(item + 0x10)) == 0) call<void>(game(kFreeItem), item);
}

inline unsigned char design_locked(void* design) {
    g_locked_next = false;
    const unsigned char locked = call<unsigned char>(reinterpret_cast<uintptr_t>(g_design_locked), design);
    if (!locked || !kit::fitted()) return locked;
    g_locked_next = true;
    kit::say("locked design: Paint Car opens with only the tiles mods add");
    return 0;
}
inline void open_editor(void* page, int what) {
    g_locked = g_locked_next && what == 2;
    g_locked_next = false;
    call<void>(reinterpret_cast<uintptr_t>(g_open_editor), page, what);
}
inline unsigned char design_blank(void* car) { return g_locked ? 0 : call<unsigned char>(reinterpret_cast<uintptr_t>(g_design_blank), car); }   // the car keeps its look
inline void save_design(void* page) {
    if (!g_locked) call<void>(reinterpret_cast<uintptr_t>(g_save_design), page);
}
inline unsigned char design_changed(void* car) { return g_locked ? 0 : call<unsigned char>(reinterpret_cast<uintptr_t>(g_design_changed), car); }

// Takes the game's own tiles out of the list, from the last.
inline void remove_game_tiles(uintptr_t list, uintptr_t list_vt) {
    uintptr_t items = 0, array = 0, tiles = 0, remove = 0, tile = 0;
    uint32_t count = 0, part = 0;
    int removed = 0;
    if (get(list_vt + 0x60, remove) && is_code(remove) && get(list + 0x50, items) && get(items + 0x30, count) && count <= 64)
        for (uint32_t i = count; i-- > 0;)
            if (get(items + 0x28, array) && get(array + 0x28, tiles) && get(tiles + i * 8, tile) && get(tile + 0x78, part) && part < kGameParts)
                call<void>(remove, list, i), ++removed;
    kit::say("locked design: %d of the game's paint tiles hidden", removed);
}

inline void on_list_built(FH2Context* c, void*) {
    if (!kit::fitted()) return;
    uintptr_t vt = 0, list = 0, list_vt = 0, items = 0, insert = 0;
    uint32_t count = 0;
    if (!get(c->rbx, vt) || vt != game(kTileVtable) || !get(c->r15 + 0x438, list) || !get(list, list_vt) || !get(list + 0x50, items) ||
        !get(list_vt + 0x40, insert) || !is_code(insert) || !get(items + 0x30, count) || count < 6 || count > 32)
        return kit::say("Paint Car: its list of tiles isn't as expected, so there's no Tire Smoke Color this time");
    uintptr_t tile = 0, payload = 0, title = 0, icon = 0;
    const unsigned char available = 1;
    call<void*>(game(kMakeTile), &tile, &kPart, kTileName, &available, &payload);
    if (!tile) return;
    wchar_t text[64] = L"";
    // L10N(card-name): the Paint Car tile for the tire smoke's color, in capitals like the game's own (PAINT RIMS)
    MultiByteToWideChar(CP_UTF8, 0, FH2_TR(kit::g_api, kit::g_mod, "paint.tile", "TIRE SMOKE COLOR"), -1, text, 63);
    call<void*>(game(kMakeWideText), &title, static_cast<const wchar_t*>(text));
    call<void>(game(kSetTitle), tile, &title);   // takes the text over
    call<void*>(game(kMakeText), &icon, "GAME:\\Media\\UI\\Textures\\Data_Bound\\Upgrade_Parts\\Custom\\tiresmoke_paint_Icon.swatchbin");
    call<void>(game(kSetIcon), tile, &icon);
    call<void>(insert, list, count, tile);
    release(tile);   // the list has its own reference
    if (g_locked) remove_game_tiles(list, list_vt);
}

inline void tile_camera(void* camera, const char* name) {
    call<void>(reinterpret_cast<uintptr_t>(g_tile_camera), camera, name && strcmp(name, kTileName) == 0 ? "LiveryPaintMenu_Rims" : name);
}

inline void closed() { g_scene = g_context = 0, g_opening_ms = 0, g_tuned = false; }
inline bool opening() { return g_opening_ms && GetTickCount64() - g_opening_ms < 10000; }

// A choice in the box (of kit::kChoices). The palette is opened as choosing the wheels' tile does.
inline void open_palette(void* scene, int item) {
    closed();
    if (!get(reinterpret_cast<uintptr_t>(scene) + 0x410, g_context) || !g_context) return closed();
    g_opening_ms = GetTickCount64();
    g_choice = item >= 0 && item < kit::kWheelChoices ? item : 0;
    void* payload = nullptr;
    call<void>(reinterpret_cast<uintptr_t>(g_select), scene, kWheels, static_cast<unsigned char>(1), &payload);
}
inline void select(void* scene, unsigned part, unsigned char open, void* payload) {
    closed();
    if (part == kPart) {   // its payload is empty: nothing to release
        if (!choice::show(scene, &open_palette)) open_palette(scene, 0);
        return;
    }
    call<void>(reinterpret_cast<uintptr_t>(g_select), scene, part, open, payload);
}
inline void on_ready(FH2Context* c, void*) {
    uintptr_t context = 0;
    if (opening() && get(c->rdi + 0x410, context) && context == g_context) g_scene = c->rdi;
    g_opening_ms = 0;
}

// The palette starts at the colour of the part, here the wheels': make it the smoke's, so it shows what the car has and
// pressing A at once keeps it.
inline void on_colour_copied(FH2Context* c, void*) {
    uintptr_t context = 0, colour = 0;
    if (!(opening() || g_scene == c->rdi) || !get(c->rdi + 0x410, context) || context != g_context || !get(c->rdi + 0x488, colour) || !colour) return;
    int first = 0;   // of the chosen wheels: they may have different colours
    while (!(kit::kChoices[g_choice].wheels >> first & 1)) ++first;
    const LONG now = kit::colour(0, first);
    *reinterpret_cast<int32_t*>(colour + 0x2C) = -1;   // not one of the maker's colours
    *reinterpret_cast<int32_t*>(colour + 0x30) = 0;    // nor a special one
    call<void>(game(kSetColour), colour, (now >> 16 & 255u) | (now & 0xFF00u) | (now & 255u) << 16 | 0xFF000000u, 0, 0);
    for (int layer = now == kit::kNoColour ? 0 : 1; layer < 3; ++layer) *reinterpret_cast<unsigned char*>(colour + 0x10 + layer) = 0;
}

// The game's colour object: whether it's a colour at all (None isn't), then its red, green and blue bytes.
inline bool read_colour(uintptr_t object, LONG& out) {
    unsigned char set = 0, rgb[3];
    out = kit::kNoColour;
    if (!object) return true;
    if (!get(object + 0x10, set) || (set && !get(object + 0x14, rgb))) return false;
    if (set) out = rgb[0] << 16 | rgb[1] << 8 | rgb[2];
    return true;
}
inline bool read_swatch(LONG& out) {
    uintptr_t item = 0, object = 0;
    call<void*>(game(kSwatch), g_scene, &item);
    const bool ok = item && get(item + 0xB8, object) && read_colour(object, out);
    release(item);
    return ok;
}

inline void focus(void* scene, void* sender) {
    const uintptr_t s = reinterpret_cast<uintptr_t>(scene);
    uintptr_t context = 0;
    if (g_scene ? s == g_scene : opening() && get(s + 0x410, context) && context == g_context) return;   // the wheels keep their paint
    call<void>(reinterpret_cast<uintptr_t>(g_focus), scene, sender);
}
inline void confirm(void* scene) {
    uintptr_t vt = 0, close = 0;
    LONG c = 0;
    if (!g_scene || reinterpret_cast<uintptr_t>(scene) != g_scene) return call<void>(reinterpret_cast<uintptr_t>(g_confirm), scene);
    if (!get(g_scene, vt) || !get(vt + 0x518, close) || !is_code(close) || !read_swatch(c)) return;
    if (g_tuned && c == g_tuned_from) c = g_tuned_to;
    kit::set_colour(kit::kChoices[g_choice].wheels, c);
    char text[16];
    kit::say("Tire Smoke Color: %s, %s", kit::kChoices[g_choice].name, kit::colour_text(c, text));
    closed();
    call<void>(close, scene);
}
inline void destroy(void* scene) {
    if (g_scene && reinterpret_cast<uintptr_t>(scene) == g_scene) closed();
    call<void>(reinterpret_cast<uintptr_t>(g_destroy), scene);
}
// Fine Tune: 0 a slider moved, 1 backed out, 2 accepted. The game's function ends the colour handle it's given, so this does.
template <int What> void tune(void* context, uintptr_t handle) {
    if (!g_scene || reinterpret_cast<uintptr_t>(context) != g_context) return call<void>(reinterpret_cast<uintptr_t>(g_tune[What]), context, handle);
    const uintptr_t object = *reinterpret_cast<uintptr_t*>(handle + 0x28);
    LONG c = 0;
    if (What == 2 && read_colour(object, c)) g_tuned_to = c, g_tuned = read_swatch(g_tuned_from);
    if (object) call<void>((*reinterpret_cast<uintptr_t**>(object))[3], object);
    call<void>(*reinterpret_cast<uintptr_t*>(game(kFreeHandle)), handle);
}

inline void install_locked_design() {
    static const unsigned char call_site[] = {0xE8, 0x3C, 0x70, 0x4F, 0x00}, blank_site[] = {0xE8, 0x76, 0x82, 0xFF, 0xFF}, open[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x55},
                               changed[] = {0x0F, 0xB6, 0x81, 0xA4, 0x01, 0x00, 0x00},
                               save[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x56};
    const FH2ModApi* a = kit::g_api;
    if (kit::call_site_matches(kDesignLockCall, call_site, 5) && kit::call_site_matches(kDesignBlankCall, blank_site, 5) && kit::code_matches(kOpenEditor, open, 7) && kit::code_matches(kDesignChanged, changed, 7) &&
        kit::code_matches(kSaveDesign, save, 7)) {
        void* const base = kit::g_game;
        auto at = [&](uintptr_t rva) { return static_cast<void*>(static_cast<unsigned char*>(base) + rva); };
        FH2Hook* hooks[] = {a->hook_function(kit::g_mod, "design changed (locked design: never)", at(kDesignChanged), reinterpret_cast<void*>(&design_changed), &g_design_changed),
                             a->hook_function(kit::g_mod, "design editor opened (locked design)", at(kOpenEditor), reinterpret_cast<void*>(&open_editor), &g_open_editor),
                             a->hook_call(kit::g_mod, "design editor's copy (locked design: not blank)", at(kDesignBlankCall), reinterpret_cast<void*>(&design_blank), &g_design_blank),
                             a->hook_function(kit::g_mod, "design Save button (locked design: off)", at(kSaveDesign), reinterpret_cast<void*>(&save_design), &g_save_design),
                             a->hook_call(kit::g_mod, "Paint Car button (locked design prompt)", at(kDesignLockCall), reinterpret_cast<void*>(&design_locked), &g_design_locked)};
        bool ok = true;
        for (FH2Hook* h : hooks) ok = ok && h;
        for (FH2Hook* h : hooks) ok = ok && a->enable_hooks(kit::g_mod, h);   // letting the button through comes last
        if (ok) return kit::say("locked designs: Paint Car offers the tiles mods add; the design stays locked");
    }
    kit::say("couldn't hook the locked design prompt: a locked design still has to be erased to pick the smoke color");
}

// After kit::g_game is known.
inline void install() {
    struct Code { uintptr_t at; unsigned char n, code[8]; };
    static const Code expected[] = {
        {kListBuilt, 6, {0x48, 0x8B, 0xD0, 0x49, 0x8B, 0xCF}},     {kMakeTile, 7, {0x48, 0x8B, 0xC4, 0x56, 0x57, 0x41, 0x54}},
        {kFreeItem, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}},      {kMakeText, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x50}},
        {kMakeWideText, 7, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x41, 0x56}}, {kSetTitle, 6, {0x48, 0x89, 0x54, 0x24, 0x10, 0x57}},
        {kSetIcon, 6, {0x48, 0x89, 0x54, 0x24, 0x10, 0x57}},       {kSelect, 7, {0x4C, 0x89, 0x4C, 0x24, 0x20, 0x41, 0x56}},
        {kColourCopied, 7, {0x48, 0x8B, 0x8F, 0x88, 0x04, 0x00, 0x00}}, {kSetColour, 6, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57}},
        {kReady, 5, {0x90, 0x48, 0x8B, 0x4D, 0xD0}},               {kFocus, 7, {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54}},
        {kConfirm, 7, {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56}}, {kSwatch, 7, {0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55}},
        {kDestroy, 6, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x57}},       {0x2F5ED2, 6, {0xFF, 0x15, 0x28, 0xB2, 0xAD, 0x01}}};
    for (const Code& e : expected)
        if (!kit::code_matches(e.at, e.code, e.n)) return kit::say("Paint Car: the game's code at %llX isn't as expected, so there's no Tire Smoke Color", static_cast<unsigned long long>(e.at));
    for (const uintptr_t at : {kTileCamera, kTuneSites[0], kTuneSites[1], kTuneSites[2]})
        if (*reinterpret_cast<unsigned char*>(game(at)) != 0xE8) return kit::say("Paint Car: a call isn't where expected, so there's no Tire Smoke Color");
    choice::init();
    const FH2ModApi* a = kit::g_api;
    FH2Hook* hooks[12];
    int n = 0;
    auto fn = [&](const char* name, uintptr_t at, auto* detour, void** real) { hooks[n++] = a->hook_function(kit::g_mod, name, reinterpret_cast<void*>(game(at)), reinterpret_cast<void*>(detour), real); };
    auto site = [&](const char* name, uintptr_t at, auto* detour, void** real) { hooks[n++] = a->hook_call(kit::g_mod, name, reinterpret_cast<void*>(game(at)), reinterpret_cast<void*>(detour), real); };
    auto at = [&](const char* name, uintptr_t rva, FH2InstructionFn f) { hooks[n++] = a->hook_instruction(kit::g_mod, name, reinterpret_cast<void*>(game(rva)), f, nullptr); };
    fn("Tire Smoke Color: focus", kFocus, &focus, &g_focus);
    fn("Tire Smoke Color: confirm", kConfirm, &confirm, &g_confirm);
    fn("Tire Smoke Color: palette closed", kDestroy, &destroy, &g_destroy);
    site("Tire Smoke Color: fine tune", kTuneSites[0], &tune<0>, &g_tune[0]);
    site("Tire Smoke Color: fine tune back", kTuneSites[1], &tune<1>, &g_tune[1]);
    site("Tire Smoke Color: fine tune accept", kTuneSites[2], &tune<2>, &g_tune[2]);
    site("Tire Smoke Color: camera", kTileCamera, &tile_camera, &g_tile_camera);
    at("Tire Smoke Color: its colour in the palette", kColourCopied, on_colour_copied);
    at("Tire Smoke Color: palette up", kReady, on_ready);
    fn("Tire Smoke Color: tile chosen", kSelect, &select, &g_select);
    at("Tire Smoke Color: tile", kListBuilt, on_list_built);   // last: no tile unless everything it needs is in
    for (int i = 0; i < n; ++i)
        if (!hooks[i] || !a->enable_hooks(kit::g_mod, hooks[i])) return kit::say("Paint Car: a hook was refused, so there's no Tire Smoke Color");
    kit::say("Paint Car: Tire Smoke Color is there for cars with the kit");
    install_locked_design();
}

}  // namespace paint
