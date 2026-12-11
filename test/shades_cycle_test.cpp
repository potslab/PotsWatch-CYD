// Shade cycle contract: SHADES COLOR walks "No glasses" first, then
// the unlocked tints, and never renumbers a tint.
//
// Tint indices are saved in NVS and travel on the wire, so the new
// entry is synthetic: it lives in s_glassesOn=false, NOT in a shifted
// shadeIdx. The saved index rides through the bare face untouched and
// the next step on continues from it -- that is what makes a legacy
// board saved with shadeIdx=2 (GREEN) and glasses off step to PURPLE
// instead of losing its tint to a modulo recompute.
//
// The cycle logic is exercised as a pure function over the same
// values ensurePrefsLoaded/cycleShadesColor shuttle through NVS,
// because squachy.cpp itself does not link into host tests.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "shades_cycle.h"

static void check_step(const char* label, ShadesCycle::State before,
                       uint8_t unlocked, ShadesCycle::State after) {
    const ShadesCycle::State got = ShadesCycle::step(before, unlocked);
    if (got.on != after.on || got.idx != after.idx) {
        std::printf("FAIL %s: {%d,%u} -> {%d,%u}, want {%d,%u}\n", label,
                    before.on ? 1 : 0, before.idx, got.on ? 1 : 0, got.idx,
                    after.on ? 1 : 0, after.idx);
        std::fflush(stdout);
        std::abort();
    }
}

int main() {
    using S = ShadesCycle::State;

    // The synthetic entry is first, and it occupies no tint index:
    // every saved shadeIdx keeps its meaning whatever the switch says.
    assert(std::strcmp(ShadesCycle::kNoGlassesName, "NO GLASSES") == 0);
    assert(ShadesCycle::name(S{false, 0}) == ShadesCycle::kNoGlassesName);
    assert(ShadesCycle::name(S{false, 2}) == ShadesCycle::kNoGlassesName);
    assert(std::strcmp(ShadesCycle::name(S{true, 0}), "CYAN") == 0);
    assert(std::strcmp(ShadesCycle::name(S{true, 1}), "PINK") == 0);
    assert(std::strcmp(ShadesCycle::name(S{true, 2}), "GREEN") == 0);
    assert(std::strcmp(ShadesCycle::name(S{true, 3}), "PURPLE") == 0);

    // Legacy board: saved GREEN with the glasses off. The name reads
    // "NO GLASSES" and the next step continues to PURPLE -- idx 2 is
    // neither lost nor recomputed modulo the unlocked count.
    check_step("legacy off(2)->purple", S{false, 2}, 4, S{true, 3});

    // Off -> next tint after the saved one; off past the last
    // unlocked tint wraps to the first unlocked tint.
    check_step("off(0)->pink",   S{false, 0}, 4, S{true, 1});
    check_step("off(3)->cyan",   S{false, 3}, 4, S{true, 0});
    check_step("off(0)->cyan,u1", S{false, 0}, 1, S{true, 0});

    // On -> next unlocked tint; last unlocked tint -> off, idx kept.
    check_step("cyan->pink",    S{true, 0}, 4, S{true, 1});
    check_step("pink->green",   S{true, 1}, 4, S{true, 2});
    check_step("green->purple", S{true, 2}, 4, S{true, 3});
    check_step("purple->off(3)", S{true, 3}, 4, S{false, 3});
    check_step("cyan->off(0),u1", S{true, 0}, 1, S{false, 0});

    // Locked tints wrap through the same points.
    check_step("pink->off(1),u2", S{true, 1}, 2, S{false, 1});
    check_step("off(1)->cyan,u2", S{false, 1}, 2, S{true, 0});
    check_step("off(1)->green,u3", S{false, 1}, 3, S{true, 2});
    check_step("green->off(2),u3", S{true, 2}, 3, S{false, 2});

    // A saved idx past the unlocked range (counts went down, RESET
    // STATS) still names by the old table -- no renumbering -- and
    // the cycle lands somewhere sane instead of sticking.
    assert(std::strcmp(ShadesCycle::name(S{true, 9}), "PINK") == 0);  // 9%4
    check_step("stale9->off(9),u1", S{true, 9}, 1, S{false, 9});
    check_step("stale9->off(9),u4", S{true, 9}, 4, S{false, 9});
    check_step("stale9off->cyan,u2", S{false, 9}, 2, S{true, 0});

    // Full lap with all tints unlocked: off(0) -> PINK -> GREEN ->
    // PURPLE -> off(3) -> CYAN -> ... Nothing skipped, nothing stuck.
    {
        S cur{false, 0};
        const S want[] = { {true, 1}, {true, 2}, {true, 3}, {false, 3}, {true, 0}, {true, 1} };
        for (S w : want) { cur = ShadesCycle::step(cur, 4); assert(cur.on == w.on && cur.idx == w.idx); }
    }
    // One tint unlocked: off -> CYAN, CYAN -> off, forever alternating.
    {
        S cur{false, 0};
        const S want[] = { {true, 0}, {false, 0}, {true, 0}, {false, 0} };
        for (S w : want) { cur = ShadesCycle::step(cur, 1); assert(cur.on == w.on && cur.idx == w.idx); }
    }
    std::puts("PASS: shades cycle (no-glasses first, tint indices preserved, unlock wrap, legacy idx continuation)");
}
