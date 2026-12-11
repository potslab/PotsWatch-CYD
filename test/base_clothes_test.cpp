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
    // but while a garment sits on its default index it PAINTS the base
    // look's own colour: a dark tee, blue shorts, yellow sneakers, and
    // the Matrix-green POTS logo. Cycling off the default index hands
    // the palette entry back, so a saved explicit choice is untouched.
    assert(BaseClothes::DEFAULT_SHIRT_COLOR == 0x2104);   // dark grey
    assert(BaseClothes::DEFAULT_SHORTS_COLOR == 0x1A7B);  // blue
    assert(BaseClothes::DEFAULT_SHOES_COLOR == 0xFEE0);   // yellow
    assert(BaseClothes::LOGO_COLOR == 0x07E0);            // Matrix green
    assert(std::strcmp(BaseClothes::DEFAULT_LOGO, "POTS") == 0);
    assert(BaseClothes::shirtColorFor(1) == 0x2104);
    assert(BaseClothes::shirtColorFor(2) == BaseClothes::color(2));
    assert(BaseClothes::shortsColorFor(0) == 0x1A7B);
    assert(BaseClothes::shortsColorFor(4) == BaseClothes::color(4));
    assert(BaseClothes::shoesColorFor(7) == 0xFEE0);
    assert(BaseClothes::shoesColorFor(0) == BaseClothes::color(0));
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
