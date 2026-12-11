// SquachWatch-CYD — the SHADES COLOR cycle: "No glasses" first, then
// the unlocked lens tints.
//
// Header-only like base_clothes.h, for the same reason: squachy.cpp
// (the settings rows) and test/shades_cycle_test.cpp must agree on
// the walk, and squachy.cpp does not link into host tests.
//
// "No glasses" is SYNTHETIC. Tint indices are saved in NVS and travel
// on the mesh wire, so giving the bare face a number would renumber
// every saved tint on every board. Instead the bare face is simply
// s_glassesOn == false over the saved shadeIdx: cycling off keeps
// the index, and the next step on continues from it (idx+1, wrapping
// to the first unlocked tint past the last one) -- a saved tint is
// never lost or recomputed just because the glasses came off (a
// legacy board saved GREEN with glasses off steps to PURPLE).
#pragma once
#include <stdint.h>

namespace ShadesCycle {

inline constexpr const char* const kNoGlassesName = "NO GLASSES";
inline constexpr const char* const TINT_NAMES[4] = { "CYAN", "PINK", "GREEN", "PURPLE" };
inline constexpr uint8_t TINT_N = 4;

struct State {
    bool    on;   // glasses shown (and not a costume's own)
    uint8_t idx;  // saved tint index 0..3 (CYAN..PURPLE); valid while off too
};

inline const char* name(State s) {
    if (!s.on) return kNoGlassesName;
    return TINT_NAMES[s.idx % TINT_N];
}

// One step forward. `unlocked` is how many tints are currently
// reachable (1..4, from pet count):
//   on,  next tint unlocked -> advance the tint, glasses stay on
//   on,  last unlocked tint -> glasses off, idx KEPT (the bare face)
//   off                     -> glasses on at idx+1, wrapping to the
//                              first unlocked tint past the last one
// A stale idx past the unlocked range (counts went down) advances
// sanely instead of sticking: on -> off (kept), off -> first tint.
inline State step(State s, uint8_t unlocked) {
    if (unlocked > TINT_N) unlocked = TINT_N;
    if (unlocked == 0) unlocked = 1;
    const bool hasNext = (uint16_t)s.idx + 1 < unlocked;
    if (!s.on) return State{ true, hasNext ? (uint8_t)(s.idx + 1) : (uint8_t)0 };
    if (hasNext) return State{ true, (uint8_t)(s.idx + 1) };
    return State{ false, s.idx };
}

} // namespace ShadesCycle
