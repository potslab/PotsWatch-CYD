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
// base look leaves it (the favourite becomes explicit).
//
// The base look is also a POSITION in each garment's colour cycle
// (round 3): the walk is BASE -> the eight saved indices -> BASE, and
// BASE is synthetic exactly like "NO GLASSES" in shades_cycle.h -- it
// holds no index of its own. While BASE is chosen the garment paints
// its base paint over whatever saved index rides underneath (State::idx
// untouched, so NVS and the wire never move); stepping out of BASE
// resumes at idx+1. A user who cycled away from the base look can
// always walk back to it. No index on NVS or the mesh wire moves.
inline constexpr uint8_t DEFAULT_SHIRT  = 1;      // BLUE (saved index)
inline constexpr uint8_t DEFAULT_SHORTS = 0;      // INDIGO (saved index)
inline constexpr uint8_t DEFAULT_SHOES  = 7;      // WHITE (saved index)
inline constexpr bool    DEFAULT_GLASSES = false;
inline constexpr bool    DEFAULT_LASHES  = true;

inline constexpr uint16_t DEFAULT_SHIRT_COLOR  = 0x2104;  // #212121 dark grey tee
inline constexpr uint16_t DEFAULT_SHORTS_COLOR = 0x1A7B;  // #1E4FD8 blue shorts
inline constexpr uint16_t DEFAULT_SHOES_COLOR  = 0xFEE0;  // #FFF000 yellow sneakers

// ---- face geometry (rework round 4) -----------------------------------
// The ears vanished when the head narrowed to 26u: the old anchor
// (±11u, 4u wide) ended flush inside the 28u keyline. The ear is now
// centred ON the head's edge (±13u), 4u wide and 5u tall, drawn behind
// the head with its own keyline grown 1px (`kb`) proud -- so the outer
// half survives the head painting over the root, with no dark seam.
// Constants so the anchor cannot drift back inside the silhouette.
inline constexpr uint8_t HEAD_HALF_W   = 13;   // 26u head
inline constexpr uint8_t EAR_CENTRE    = 13;   // on the head's edge
inline constexpr uint8_t EAR_W         = 4;
inline constexpr uint8_t EAR_H         = 5;
inline constexpr uint8_t EAR_Y         = 14;   // centre, units below hh
// Ear outer reach beyond the fill: half-width + 1px keyline, in units.
inline constexpr uint8_t EAR_OUTER_REACH = EAR_CENTRE + EAR_W / 2 + 1;

// Lash flicks: two strokes from the eye's outer top corner, fanning
// up-and-out, of unequal length (the temple one longer). Both start
// ON the corner pixel, so rounding at small scales cannot detach
// them from the lid. Unit offsets from the corner, x signed outward.
inline constexpr int8_t LASH_SHORT_DX = 1, LASH_SHORT_DY = -2;
inline constexpr int8_t LASH_LONG_DX  = 2, LASH_LONG_DY  = -3;
inline constexpr uint16_t LOGO_COLOR           = 0x07E0;  // #00FF00 Matrix green
inline constexpr const char* const DEFAULT_LOGO = "POTS";
// What the Settings row calls the base-look position: BASE itself is
// the cycle position's name (the walk goes ... WHITE -> BASE LOOK ->
// INDIGO ...), so the label means exactly the dark tee / blue shorts /
// yellow sneakers set, over whatever saved index rides underneath.
inline constexpr const char* const BASE_LOOK_NAME = "BASE LOOK";

// One garment's colour-cycle position: the synthetic base look, or a
// saved palette index. `idx` is always the saved index -- it stays
// valid (and keeps its NVS/wire meaning) while `base` is chosen; the
// base look simply paints over it.
struct State {
    bool    base;
    uint8_t idx;
};

// One step along BASE -> 0..7 -> BASE. Entering BASE keeps idx; leaving
// it resumes at idx+1 (wrapping 7 -> 0). Mirrors ShadesCycle::step: a
// synthetic position, never a renumbered saved value.
inline State stepCycle(State s) {
    if (s.base) return State{false, (uint8_t)((s.idx + 1) % COLOR_N)};
    if ((uint16_t)s.idx + 1 >= COLOR_N) return State{true, (uint8_t)(s.idx % COLOR_N)};
    return State{false, (uint8_t)(s.idx + 1)};
}

// The colour a saved index actually paints. In the base-look position
// the garment paints its base paint whatever index rides underneath;
// off it, every index paints its palette RGB.
inline uint16_t shirtColorFor(uint8_t idx, bool baseLook) {
    return baseLook ? DEFAULT_SHIRT_COLOR : color(idx);
}
inline uint16_t shortsColorFor(uint8_t idx, bool baseLook) {
    return baseLook ? DEFAULT_SHORTS_COLOR : color(idx);
}
inline uint16_t shoesColorFor(uint8_t idx, bool baseLook) {
    return baseLook ? DEFAULT_SHOES_COLOR : color(idx);
}
// The Settings label for the same choice -- one source for label and
// render, so the two cannot drift apart again.
inline const char* shirtNameFor(uint8_t idx, bool baseLook) {
    return baseLook ? BASE_LOOK_NAME : colorName(idx);
}
inline const char* shortsNameFor(uint8_t idx, bool baseLook) {
    return baseLook ? BASE_LOOK_NAME : colorName(idx);
}
inline const char* shoesNameFor(uint8_t idx, bool baseLook) {
    return baseLook ? BASE_LOOK_NAME : colorName(idx);
}
// The Matrix wordmark belongs to the base tee only: the base-look
// position. A saved-index tee is a plain tee, the default index
// included -- but the base position over any saved idx wears it.
inline bool wearsLogo(uint8_t /*shirtIdx*/, bool baseLook) {
    return baseLook;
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
