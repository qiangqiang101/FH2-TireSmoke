// "Which wheels?": the game's own message box over the Paint Car menu, with all wheels, the front or rear ones, and each wheel in it.
//
// The platform's show_message_box can't be called from there (only from its own pages' callbacks), so the box is made as
// the platform makes its own (fh2-mod-platform/src/settings.cpp, MIT License, Copyright (c) Trinculo54, which worked out
// all of the game's code used here). B closes it without calling anything; it also closes by itself after a choice.
#pragma once

#include "kit.h"

namespace choice {

const uintptr_t kTextVtable = 0x2EB0E30, kGetText = 0x123D720;   // the game's localised string, and slot 7 of it
const uintptr_t kMakeItems = 0xC65230;     // (out): an empty collection
const uintptr_t kMakeItem = 0xC65AB0;      // (out, const int* id, label*)
const uintptr_t kShow = 0xD09D00;          // (page, title*, message*, items + 0x38) -> the box
const uintptr_t kButtons = 0xDD8820;       // (box, 6): its button hints
const uintptr_t kOnEvent = 0xDD86F0;       // (box, 2: an item was chosen, std::function<void()>*, true)
const uintptr_t kChosen = 0xE01A60;        // (box) -> the item, its id at +0x68
const uintptr_t kFree = 0x257730, kSomeType = 0xD0FBC0;

typedef void (*ChosenFn)(void* page, int item);
inline ChosenFn g_chosen;
inline bool g_ok;

template <typename R, typename... A> R call(uintptr_t rva, A... a) { return reinterpret_cast<R (*)(A...)>(kit::g_game + rva)(a...); }

// One of our texts as the game's localised string; never freed. The text is looked up each time it's shown.
struct Text { void** vt; uint16_t table, pad; uint32_t id; volatile LONG refs; int32_t pad2; unsigned key; };
inline void* g_text_vt[11];
inline Text g_texts[2 + kit::kWheelChoices];
inline const uint16_t* get_text(Text* t) { return kit::our_text(t->key); }
inline Text** clone_text(Text* t, Text** out) { return InterlockedIncrement(&t->refs), *out = t, out; }

// An MSVC std::function<void()> of ours: its implementation object, on the heap.
struct Handler { void** vt; void *box, *page; };
inline Handler* copy_handler(Handler* h, void* where) {
    Handler* n = static_cast<Handler*>(where ? where : HeapAlloc(GetProcessHeap(), 0, sizeof(Handler)));
    if (n) *n = *h;
    return n;
}
inline void run_handler(Handler* h) {
    const unsigned char* item = call<unsigned char*>(kChosen, h->box);
    if (item && kit::mapped(item + 0x68, 4)) g_chosen(h->page, *reinterpret_cast<const int*>(item + 0x68));
}
inline const void* handler_type(Handler*) { return call<const void*>(kSomeType); }
inline void delete_handler(Handler* h, bool heap) { if (heap) HeapFree(GetProcessHeap(), 0, h); }
inline void* end_handler(Handler* h, unsigned) { return h; }
inline void* handler_target(Handler* h) { return &h->box; }
inline void* g_handler_vt[7] = {reinterpret_cast<void*>(&copy_handler), reinterpret_cast<void*>(&copy_handler), reinterpret_cast<void*>(&run_handler),
                                reinterpret_cast<void*>(&handler_type), reinterpret_cast<void*>(&delete_handler), reinterpret_cast<void*>(&end_handler),
                                reinterpret_cast<void*>(&handler_target)};

inline void release(unsigned char* o) {
    if (o && InterlockedDecrement(reinterpret_cast<volatile LONG*>(o + 0x10)) == 0) call<void>(kFree, o);
}

// The box over `page`; `chosen` gets the page and which item (of kit::kChoices). On the game's UI thread.
inline bool show(void* page, ChosenFn chosen) {
    if (!g_ok) return false;
    unsigned char* items = nullptr;
    call<void*>(kMakeItems, &items);
    if (!items) return false;
    for (int i = 0; i < kit::kWheelChoices; ++i) {
        unsigned char* item = nullptr;
        Text* label = &g_texts[2 + i];
        call<void*>(kMakeItem, &item, &i, &label);
        if (!item) return release(items), false;
        const int count = *reinterpret_cast<int*>(*reinterpret_cast<unsigned char**>(items + 0x50) + 0x30);
        reinterpret_cast<void (*)(void*, int, void*)>((*reinterpret_cast<void***>(items))[8])(items, count, item);
        release(item);
    }
    Text *title = &g_texts[0], *message = &g_texts[1];
    void* box = call<void*>(kShow, page, &title, &message, items + 0x38);
    if (box) {
        g_chosen = chosen;
        call<void>(kButtons, box, 6);
        Handler h{g_handler_vt, box, page};
        struct { void* space[3]; void* impl; } fn = {{}, copy_handler(&h, nullptr)};   // the game deletes it
        call<void>(kOnEvent, box, 2, &fn, true);
    }
    release(items);
    return box != nullptr;
}

// After kit::g_game is known.
inline void init() {
    struct Code { uintptr_t at; unsigned char code[8]; };
    static const Code expected[] = {{kMakeItems, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0xC7}}, {kMakeItem, {0x40, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83}},
                                    {kShow, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C}},      {kButtons, {0x40, 0x55, 0x56, 0x57, 0x48, 0x8D, 0xAC, 0x24}},
                                    {kOnEvent, {0x4C, 0x89, 0x44, 0x24, 0x18, 0x56, 0x57, 0x41}},   {kChosen, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},
                                    {kSomeType, {0x48, 0x8D, 0x05, 0x09, 0x53, 0x63, 0x02, 0xC3}},  {kFree, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}}};
    for (const Code& e : expected)
        if (!kit::code_matches(e.at, e.code, sizeof e.code)) return kit::say("Paint Car: the game's box isn't as expected, so Tire Smoke Color is for all wheels at once");
    memcpy(g_text_vt, kit::g_game + kTextVtable, sizeof g_text_vt);
    if (g_text_vt[7] != kit::g_game + kGetText) return kit::say("Paint Car: the game's texts aren't as expected, so Tire Smoke Color is for all wheels at once");
    g_text_vt[7] = reinterpret_cast<void*>(&get_text), g_text_vt[8] = reinterpret_cast<void*>(&clone_text);
    for (int i = 0; i < 2 + kit::kWheelChoices; ++i) g_texts[i] = {g_text_vt, 0xFFFF, 0, 0, 1 << 20, 0, kit::kKeyBoxTitle + static_cast<unsigned>(i)};
    g_ok = true;
}

}  // namespace choice
