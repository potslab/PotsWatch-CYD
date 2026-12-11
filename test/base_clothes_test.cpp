// The base look's contract (avatar-spec.md §1/§4): palette values and the
// fresh-NVS defaults -- tee BLUE(1), shorts INDIGO(0), shoes WHITE(7),
// glasses OFF, lashes ON. The outfit predicate is checked against the real
// OutfitId order, so renumbering an outfit breaks this test, not a screen.
#include "base_clothes.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
    assert(BaseClothes::COLOR_N == 8);
    assert(BaseClothes::color(0) == 0x4810);   // INDIGO
    assert(BaseClothes::color(1) == 0x19D1);   // BLUE
    assert(BaseClothes::color(2) == 0xC0B1);   // MAGENTA
    assert(BaseClothes::color(3) == 0x0BEF);   // TEAL
    assert(BaseClothes::color(4) == 0xC143);   // CRIMSON
    assert(BaseClothes::color(5) == 0x69F3);   // PURPLE
    assert(BaseClothes::color(6) == 0xE301);   // ORANGE
    assert(BaseClothes::color(7) == 0xFFFF);   // WHITE
    assert(BaseClothes::color(9) == BaseClothes::color(1));  // wraps, no OOB
    assert(std::strcmp(BaseClothes::colorName(1), "BLUE") == 0);
    assert(std::strcmp(BaseClothes::colorName(0), "INDIGO") == 0);
    assert(std::strcmp(BaseClothes::colorName(7), "WHITE") == 0);

    // Fresh-NVS defaults (the contract's one deliberate change from legacy).
    assert(BaseClothes::DEFAULT_SHIRT == 1);
    assert(BaseClothes::DEFAULT_SHORTS == 0);
    assert(BaseClothes::DEFAULT_SHOES == 7);
    assert(!BaseClothes::DEFAULT_GLASSES);
    assert(BaseClothes::DEFAULT_LASHES);

    // The user's base look (2026-12-11): the default INDICES still save
    // BLUE/INDIGO/WHITE -- renumbering them would recolour every board --
    // but the base look itself is a separate CHOICE, not an index: a dark
    // tee with a Matrix-green POTS mark, blue shorts, yellow sneakers.
    // A fresh board (no saved favourite) starts there. A board whose NVS
    // already carries an explicit choice keeps that choice's exact palette
    // RGB, even when the saved index happens to be the legacy default
    // (BLUE 1 / INDIGO 0 / WHITE 7): the old default is a saved colour,
    // not a request for the new look. Cycling back onto a default index
    // therefore never silently repaints it dark/blue/yellow -- the base
    // look's own colours come only with the base-look choice itself.
    assert(BaseClothes::DEFAULT_SHIRT_COLOR == 0x2104);   // dark grey
    // Face geometry (round 4): the ear must protrude past the 26u
    // head's edge -- centred on it, not flush inside the keyline --
    // and the lash flicks fan up-and-out, unequal, from the corner.
    assert(BaseClothes::HEAD_HALF_W == 13);
    assert(BaseClothes::EAR_CENTRE >= BaseClothes::HEAD_HALF_W);
    assert(BaseClothes::EAR_OUTER_REACH > BaseClothes::HEAD_HALF_W + 1);
    assert(BaseClothes::EAR_W >= 4 && BaseClothes::EAR_H >= 5);
    assert(BaseClothes::LASH_SHORT_DX > 0 && BaseClothes::LASH_SHORT_DY < 0);
    assert(BaseClothes::LASH_LONG_DX > BaseClothes::LASH_SHORT_DX);
    assert(BaseClothes::LASH_LONG_DY < BaseClothes::LASH_SHORT_DY);
    assert(BaseClothes::DEFAULT_SHORTS_COLOR == 0x1A7B);  // blue
    assert(BaseClothes::DEFAULT_SHOES_COLOR == 0xFEE0);   // yellow
    assert(BaseClothes::LOGO_COLOR == 0x07E0);            // Matrix green
    assert(std::strcmp(BaseClothes::DEFAULT_LOGO, "POTS") == 0);

    // The base-look CHOICE paints the base look; a saved palette choice
    // paints its exact palette RGB at every index, defaults included.
    // The base look is a synthetic cycle position (like "NO GLASSES"
    // for the shades): while it is chosen the garment paints its base
    // paint whatever the saved index underneath is, so choosing it
    // back never loses that index and never needs it reset to default.
    assert(BaseClothes::shirtColorFor(1, true)  == 0x2104);
    assert(BaseClothes::shirtColorFor(1, false) == BaseClothes::color(1));  // saved BLUE stays BLUE
    assert(BaseClothes::shirtColorFor(2, false) == BaseClothes::color(2));
    assert(BaseClothes::shirtColorFor(2, true)  == 0x2104);  // base over a saved MAGENTA idx
    assert(BaseClothes::shirtColorFor(7, true)  == 0x2104);  // ...and over WHITE too
    assert(BaseClothes::shortsColorFor(0, true)  == 0x1A7B);
    assert(BaseClothes::shortsColorFor(0, false) == BaseClothes::color(0)); // saved INDIGO stays INDIGO
    assert(BaseClothes::shortsColorFor(4, true)  == 0x1A7B);
    assert(BaseClothes::shoesColorFor(7, true)  == 0xFEE0);
    assert(BaseClothes::shoesColorFor(7, false) == BaseClothes::color(7));  // saved WHITE stays WHITE
    assert(BaseClothes::shoesColorFor(0, false) == BaseClothes::color(0));
    assert(BaseClothes::shoesColorFor(3, true)  == 0xFEE0);

    // The return path: ONE cycle walk over BASE + the 8 saved indices.
    // Entering BASE keeps the saved index underneath (idx untouched,
    // so NVS/wire values never move); leaving BASE resumes at idx+1,
    // wrapping 7 -> 0. A fresh board starts BASE over its default idx,
    // so its first step lands on default+1 -- the old fresh behaviour.
    {
        using S = BaseClothes::State;
        S s{true, BaseClothes::DEFAULT_SHIRT};              // fresh tee: BASE over BLUE(1)
        s = BaseClothes::stepCycle(s);
        assert(!s.base && s.idx == 2);                      // MAGENTA, as a fresh cycle did
        s = BaseClothes::stepCycle(S{false, 6});
        assert(!s.base && s.idx == 7);
        s = BaseClothes::stepCycle(S{false, 7});
        assert(s.base && s.idx == 7);                       // BASE taken, WHITE idx kept
        s = BaseClothes::stepCycle(s);
        assert(!s.base && s.idx == 0);                      // resumes below the kept idx
        // Full lap from a saved choice reaches BASE and comes back.
        S lap{false, 5};
        for (int i = 0; i < 3; i++) lap = BaseClothes::stepCycle(lap);
        assert(lap.base && lap.idx == 7);
        lap = BaseClothes::stepCycle(lap);
        assert(!lap.base && lap.idx == 0);
        lap = BaseClothes::stepCycle(lap);
        assert(!lap.base && lap.idx == 1);                  // BLUE palette, NOT the base paint
        assert(BaseClothes::shirtColorFor(lap.idx, lap.base) == BaseClothes::color(1));
        // Shoes: fresh BASE sits over WHITE(7), so one step wraps to 0.
        S shoe{true, BaseClothes::DEFAULT_SHOES};
        shoe = BaseClothes::stepCycle(shoe);
        assert(!shoe.base && shoe.idx == 0);
    }

    // The settings label names what is actually painted, from the same
    // single source as the render: in the base look the row reads
    // BASE LOOK (the synthetic cycle position above -- dark tee with
    // the POTS mark, blue shorts, yellow sneakers); a saved choice
    // reads its palette name back, defaults included.
    assert(std::strcmp(BaseClothes::shirtNameFor(1, true),  "BASE LOOK") == 0);
    assert(std::strcmp(BaseClothes::shirtNameFor(2, true),  "BASE LOOK") == 0);
    assert(std::strcmp(BaseClothes::shirtNameFor(1, false), "BLUE") == 0);
    assert(std::strcmp(BaseClothes::shirtNameFor(2, false), "MAGENTA") == 0);
    assert(std::strcmp(BaseClothes::shortsNameFor(0, true),  "BASE LOOK") == 0);
    assert(std::strcmp(BaseClothes::shortsNameFor(0, false), "INDIGO") == 0);
    assert(std::strcmp(BaseClothes::shoesNameFor(7, true),  "BASE LOOK") == 0);
    assert(std::strcmp(BaseClothes::shoesNameFor(7, false), "WHITE") == 0);
    // The Matrix wordmark belongs to the base tee only: the base-look
    // position, over whatever saved index rides underneath it.
    assert(BaseClothes::wearsLogo(1, true));
    assert(BaseClothes::wearsLogo(7, true));
    assert(!BaseClothes::wearsLogo(1, false));
    assert(!BaseClothes::wearsLogo(2, false));
    // The palette itself is frozen (NVS + wire): the base-look colours
    // live beside it, never inside it.
    assert(BaseClothes::color(1) == 0x19D1);
    assert(BaseClothes::color(7) == 0xFFFF);

    // Only NONE/TINFOIL/WOLFPELT/CHROMEWING wear the base clothes; every
    // other costume (indices 20/21 included) dresses or recolours the body.
    assert(BaseClothes::wearsBaseClothes(0));    // NONE
    assert(BaseClothes::wearsBaseClothes(3));    // TINFOIL
    assert(BaseClothes::wearsBaseClothes(10));   // WOLFPELT
    assert(BaseClothes::wearsBaseClothes(11));   // CHROMEWING
    assert(!BaseClothes::wearsBaseClothes(1));   // TANOOKI
    assert(!BaseClothes::wearsBaseClothes(7));   // SPACE
    assert(!BaseClothes::wearsBaseClothes(12));  // VOIDEYE
    assert(!BaseClothes::wearsBaseClothes(13));  // PARKA
    assert(!BaseClothes::wearsBaseClothes(16));  // OVER9000
    assert(!BaseClothes::wearsBaseClothes(18));  // TH3_0N3
    assert(!BaseClothes::wearsBaseClothes(19));  // STRIPES
    assert(!BaseClothes::wearsBaseClothes(20));  // MOTH_HOOD
    assert(!BaseClothes::wearsBaseClothes(21));  // RED_WINGS
    assert(!BaseClothes::wearsBaseClothes(22));  // COUNT / unknown -> safe
    std::puts("PASS: base clothes palette, defaults and outfit predicate");
}
