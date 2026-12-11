// SquachWatch-CYD — the base look: palette, fresh-NVS defaults and which
// costumes wear it (avatar-spec.md §1/§4, measured against the Pots
// reference at pusi/firmwares/PotsWatch 42712a0 and PotsCharm 60e0e50).
//
// Header-only on purpose: the drawing path (squachy.cpp, ~9.4k lines),
// the settings rows and test/base_clothes_test.cpp all read one table, so
// the palette and the predicate cannot drift between them. Host-tested
// because a wrong index here is a wrong COLOUR, not a crash.
//
// The outfit predicate takes the RAW outfit index, not the OutfitId enum:
// the enum is file-private in squachy.cpp and order is load-bearing (the
// indices travel over the mesh wire and live in NVS). NONE=0, TINFOIL=3,
// WOLFPELT=10, CHROMEWING=11 -- pinned by the test, so renumbering breaks
// the test loudly instead of dressing the wrong costume.
#pragma once
#include <stdint.h>

namespace BaseClothes {

// One shared palette for tee, shorts and sneakers; each garment cycles its
// own index into it. Values are the reference CLOTH_COLORS verbatim --
// they are the SAVED indices (NVS + the mesh look extension), so the table
// is frozen: renumbering it would recolour every board in the field.
inline constexpr uint16_t COLORS[8] = {
    (uint16_t)0x4810,  // INDIGO
    (uint16_t)0x19D1,  // BLUE
    (uint16_t)0xC0B1,  // MAGENTA
    (uint16_t)0x0BEF,  // TEAL
    (uint16_t)0xC143,  // CRIMSON
    (uint16_t)0x69F3,  // PURPLE
    (uint16_t)0xE301,  // ORANGE
    (uint16_t)0xFFFF,  // WHITE
};
inline constexpr const char* const COLOR_NAMES[8] = {
    "INDIGO", "BLUE", "MAGENTA", "TEAL", "CRIMSON", "PURPLE", "ORANGE", "WHITE",
};
inline constexpr uint8_t COLOR_N = 8;

inline uint16_t color(uint8_t idx) { return COLORS[idx % COLOR_N]; }
inline const char* colorName(uint8_t idx) { return COLOR_NAMES[idx % COLOR_N]; }

// Fresh-NVS defaults. Glasses OFF is the contract's one deliberate change
// from the legacy default ON: a new board starts bare-eyed, lashes on.
// A saved value is never overwritten by these -- they only seed getBool/
// getUChar fallbacks in ensurePrefsLoaded().
//
// The INDICES stay the legacy ones (BLUE 1 / INDIGO 0 / WHITE 7) because
// they are what NVS and the wire carry; what the base look LOOKS like is
// decided by the *_COLOR constants below. The base look is a separate
// CHOICE from the index (rework round 2): a fresh board -- one whose NVS
// carries no explicit favourite yet -- starts in it, and while a garment
// sits on its default index the choice paints the base look's own colour
// (dark tee, blue shorts, yellow sneakers). A board whose NVS already
// carries an explicit saved choice is NOT in the base look: it keeps that
// choice's exact palette RGB at every index, the legacy defaults
// included, so saved BLUE stays the BLUE it was saved as. Cycling a
// favourite onto a default index therefore never silently repaints it.
//
// The choice itself is keyed off keys that did not exist before this
// round (shirtBase/shortsBase/shoeBase, read with isKey): no key at all
// means the saved index (if any) IS an explicit choice, so legacy boards
// keep their colours verbatim and only a factory-fresh NVS (no index
// keys either) starts in the base look. Choosing a colour while in the
// base look leaves it (the favourite becomes explicit); the base look
// returns only on a fresh NVS. No index on NVS or the mesh wire moves.
inline constexpr uint8_t DEFAULT_SHIRT  = 1;      // BLUE (saved index)
inline constexpr uint8_t DEFAULT_SHORTS = 0;      // INDIGO (saved index)
inline constexpr uint8_t DEFAULT_SHOES  = 7;      // WHITE (saved index)
inline constexpr bool    DEFAULT_GLASSES = false;
inline constexpr bool    DEFAULT_LASHES  = true;

inline constexpr uint16_t DEFAULT_SHIRT_COLOR  = 0x2104;  // #212121 dark grey tee
inline constexpr uint16_t DEFAULT_SHORTS_COLOR = 0x1A7B;  // #1E4FD8 blue shorts
inline constexpr uint16_t DEFAULT_SHOES_COLOR  = 0xFEE0;  // #FFF000 yellow sneakers
inline constexpr uint16_t LOGO_COLOR           = 0x07E0;  // #00FF00 Matrix green
inline constexpr const char* const DEFAULT_LOGO = "POTS";
// What the Settings row calls the base look's paints -- the name of the
// colour actually drawn, so the label cannot lie about the tee.
inline constexpr const char* const DEFAULT_SHIRT_NAME  = "DARK GREY";
inline constexpr const char* const DEFAULT_SHORTS_NAME = "BLUE";
inline constexpr const char* const DEFAULT_SHOES_NAME  = "YELLOW";

// The colour a saved index actually paints. `baseLook` is the base-look
// choice: it lifts a default index to its base paint and is inert on
// every other index; without it every index paints its palette RGB.
inline uint16_t shirtColorFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHIRT) ? DEFAULT_SHIRT_COLOR : color(idx);
}
inline uint16_t shortsColorFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHORTS) ? DEFAULT_SHORTS_COLOR : color(idx);
}
inline uint16_t shoesColorFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHOES) ? DEFAULT_SHOES_COLOR : color(idx);
}
// The Settings label for the same choice -- one source for label and
// render, so the two cannot drift apart again.
inline const char* shirtNameFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHIRT) ? DEFAULT_SHIRT_NAME : colorName(idx);
}
inline const char* shortsNameFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHORTS) ? DEFAULT_SHORTS_NAME : colorName(idx);
}
inline const char* shoesNameFor(uint8_t idx, bool baseLook) {
    return (baseLook && idx == DEFAULT_SHOES) ? DEFAULT_SHOES_NAME : colorName(idx);
}
// The Matrix wordmark belongs to the base tee only: the base-look choice
// on the default shirt index. A saved BLUE tee is a plain tee.
inline bool wearsLogo(uint8_t shirtIdx, bool baseLook) {
    return baseLook && shirtIdx == DEFAULT_SHIRT;
}

// Costumes that add nothing over torso, hips or feet -- a foil hat, a pelt
// on the back, a pair of wings -- so the tee/shorts/sneakers still show
// under them. Everything that dresses or recolours the body keeps the
// base clothes OFF, so the two never fight.
inline bool wearsBaseClothes(uint8_t outfitIdx) {
    return outfitIdx == 0   // NONE
        || outfitIdx == 3   // TINFOIL
        || outfitIdx == 10  // WOLFPELT
        || outfitIdx == 11; // CHROMEWING
}

} // namespace BaseClothes
