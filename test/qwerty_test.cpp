// The QWERTY keyboard's geometry, hit test and touch filter.
//
// Two of these cases are regressions with names. The first mockup drew
// backspace on top of M. Its successor drew them apart and then gave wide
// keys a head start in the hit test that reached back into M anyway -- a key
// you could see you were pressing, resolving to the one beside it. Both are
// pinned below at both rotations, and the second is checked the only way that
// proves it: every pixel inside every key.
//
// The touch filter is here because it is the half a browser mockup cannot
// show. A pointer event hands over a clean coordinate on release; a resistive
// panel does not.
#include "qwerty.h"
#include "test_util.h"
#include <cstdio>
#include <string.h>

using namespace Qwerty;

struct Screen { int w, h; const char* name; };
static const Screen SCREENS[] = { {320, 240, "landscape"}, {240, 320, "portrait"} };

static int find(const Key* k, uint8_t n, char ch) {
    for (uint8_t i = 0; i < n; i++) if (k[i].ch == ch) return i;
    return -1;
}
static bool overlap(const Key& a, const Key& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}


// ---- Russian board (RU build) -------------------------------------------
// 33 letters incl. Ё as its own key; transliteration only emits
// MeshMsg::TEXT_CHARSET bytes, Ё/ё -> YO (not E), case folds.
static void ruBoardChecks(const Screen& s, bool message) {
    Key rk[KEY_N];
    const int top = BAND_TOP, bot = s.h - BAND_BOTTOM_INSET;
    const uint8_t n = layout(s.w, top, bot, rk, message, Board::RU);
    char m[96];
    snprintf(m, sizeof m, "RU board complete (%s, %s)", s.name, message ? "message" : "name");
    (void)m;
    ck("RU board present", n >= 36);
    bool seen[RU_N] = {0};
    int bksp = 0, yo = 0;
    for (uint8_t i = 0; i < n; i++) {
        char ch = rk[i].ch;
        if (isRuKey(ch)) { uint8_t ix = (uint8_t)(ch - RU_BASE); if (ix < RU_N) seen[ix] = true; if (ix == 32) yo++; }
        if (ch == BKSP) bksp++;
        ck("RU key inside screen+band", rk[i].x >= 0 && rk[i].y >= top && rk[i].x + rk[i].w <= s.w && rk[i].y + rk[i].h <= bot);
        ck("RU key hittable (>=18px)", rk[i].w >= 18 && rk[i].h >= 18);
        for (uint8_t j = 0; j < i; j++) ck("RU keys disjoint", !overlap(rk[i], rk[j]));
    }
    bool all = true; for (int i = 0; i < RU_N; i++) all = all && seen[i];
    ck("every RU letter exactly once (incl Ё)", all);
    ck("Ё key present exactly once", yo == 1);
    ck("BKSP present exactly once", bksp == 1);
    for (uint8_t i = 0; i < n; i++)
        ck("RU pixel-in-key resolves to itself",
           keyAt(rk, n, rk[i].x + rk[i].w - 1, rk[i].y + rk[i].h - 1, 0) == (int)i);
    ck("Ё glyph is Ё", strcmp(ruGlyph(32), "Ё") == 0);
    ck("Ё transliterates to YO", strcmp(ruTr(32), "YO") == 0);
    ck("Щ transliterates to SHCH", strcmp(ruTr(8), "SHCH") == 0);
    for (int i = 0; i < RU_N; i++) {
        for (const char* s2 = ruTr(i); *s2; s2++)
            ck("RU_TR byte is air-charset", (*s2 >= 'A' && *s2 <= 'Z') || *s2 == '\'');
        ck("RU glyph non-empty", ruGlyph(i)[0] != 0);
    }
    char dst[64];
    ck("transliterate ПРИВЕТ", transliterateRu("ПРИВЕТ", dst, sizeof dst) == 6 && strcmp(dst, "PRIVET") == 0);
    transliterateRu("ёлка", dst, sizeof dst);
    ck("transliterate ёлка -> YOLKA", strcmp(dst, "YOLKA") == 0);
    transliterateRu("мир", dst, sizeof dst);
    ck("lowercase folds", strcmp(dst, "MIR") == 0);
    transliterateRu("Hi, мир!", dst, sizeof dst);
    ck("mixed ascii folds + punct", strcmp(dst, "HI, MIR!") == 0);
    transliterateRu("код 42", dst, sizeof dst);
    ck("digits pass", strcmp(dst, "KOD 42") == 0);
    transliterateRu("АБ", dst, 2);
    ck("cap respected, NUL-terminated", dst[1] == 0 && strlen(dst) <= 1);
    transliterateRu("€А", dst, sizeof dst);
    ck("3-byte codepoint dropped whole", strcmp(dst, "A") == 0);
}

int main() {
    Key k[KEY_N];
    char msg[96];

    for (int ext = 0; ext < 2; ext++)
    for (const Screen& s : SCREENS) {
        // The band the device actually gives the keyboard -- for a name, and
        // for a message, which adds a digit row and punctuation.
        const int top = BAND_TOP, bot = s.h - BAND_BOTTOM_INSET;
        const uint8_t n = layout(s.w, top, bot, k, ext != 0);
        // The key backspace follows: M on the name board, the apostrophe
        // after M on the message board.
        const char* kind = ext ? "message" : "name";
        const int mi = find(k, n, ext ? '\'' : 'M'), bi = find(k, n, BKSP);

        snprintf(msg, sizeof msg, "The board is complete (%s, %s)", s.name, kind); suite(msg);
        {
            ck(ext ? "forty-six keys" : "thirty keys", n == (ext ? 46 : 30));
            if (ext) {
                bool extra = true;
                for (const char* c = "0123456789.,?!'-"; *c; c++) {
                    int count = 0;
                    for (uint8_t i = 0; i < n; i++) if (k[i].ch == *c) count++;
                    if (count != 1) extra = false;
                }
                ck("every digit and mark exactly once", extra);
            }
            bool letters = true;
            for (char c = 'A'; c <= 'Z'; c++) {
                int count = 0;
                for (uint8_t i = 0; i < n; i++) if (k[i].ch == c) count++;
                if (count != 1) letters = false;
            }
            ck("every letter exactly once", letters);
            ck("space",     find(k, n, ' ') >= 0);
            ck("backspace", bi >= 0);
            // The message board clears; the name board shuffles the curated
            // name instead, in the same slot (v1.7.8).
            if (ext) ck("clear",   find(k, n, CLR)  >= 0);
            else     ck("shuffle", find(k, n, SHUF) >= 0);
            ck("OK",        find(k, n, OK)  >= 0);
        }

        snprintf(msg, sizeof msg, "Every key is on screen, in its band (%s, %s)", s.name, kind); suite(msg);
        {
            bool inside = true, sane = true;
            for (uint8_t i = 0; i < n; i++) {
                if (k[i].x < 0 || k[i].x + k[i].w > s.w ||
                    k[i].y < top || k[i].y + k[i].h > bot) inside = false;
                if (k[i].w < 18 || k[i].h < 18) sane = false;
            }
            ck("inside the screen and inside the band", inside);
            ck("no key under 18px in either direction", sane);
        }

        snprintf(msg, sizeof msg, "No two keys overlap (%s, %s)", s.name, kind); suite(msg);
        {
            bool clean = true;
            for (uint8_t i = 0; i < n; i++)
                for (uint8_t j = i + 1; j < n; j++)
                    if (overlap(k[i], k[j])) clean = false;
            ck("every pair of keys is disjoint", clean);
        }

        snprintf(msg, sizeof msg, "Backspace does not cover the key before it (%s, %s)", s.name, kind); suite(msg);
        if (mi >= 0 && bi >= 0) {
            const Key& m = k[mi];
            const Key& b = k[bi];
            ck("they share a row",               m.y == b.y && m.h == b.h);
            ck("backspace starts after M ends",  b.x >= m.x + m.w);
            ck("with the full gap between them", b.x - (m.x + m.w) == BKSP_GAP);
        } else {
            ck("M and backspace both exist", false);
        }

        snprintf(msg, sizeof msg, "What you see is what you press (%s, %s)", s.name, kind); suite(msg);
        {
            // Every pixel of every key. Not a sample -- the bug this replaces
            // was a few columns wide, at one edge, of one key.
            long wrong = 0;
            for (uint8_t i = 0; i < n; i++)
                for (int y = k[i].y; y < k[i].y + k[i].h; y++)
                    for (int x = k[i].x; x < k[i].x + k[i].w; x++)
                        if (keyAt(k, n, x, y, 0) != i) wrong++;
            ck("every pixel inside a key resolves to that key", wrong == 0);

            if (mi >= 0 && bi >= 0) {
                const Key& m = k[mi];
                const int midY = m.y + m.h / 2;
                ck("M's last column is M",
                   keyAt(k, n, m.x + m.w - 1, midY, 0) == mi);
                ck("one pixel into the gutter is still M",
                   keyAt(k, n, m.x + m.w, midY, 8) == mi);
                ck("the pixel just before backspace is backspace",
                   keyAt(k, n, m.x + m.w + BKSP_GAP - 1, midY, 8) == bi);
            }
        }

        snprintf(msg, sizeof msg, "The gutters are live (%s, %s)", s.name, kind); suite(msg);
        {
            // Nearest-rectangle means a press between two keys is not a press
            // on nothing. Anywhere inside the keyboard's outline resolves.
            int x0 = s.w, y0 = s.h, x1 = 0, y1 = 0;
            for (uint8_t i = 0; i < n; i++) {
                if (k[i].x < x0) x0 = k[i].x;
                if (k[i].y < y0) y0 = k[i].y;
                if (k[i].x + k[i].w > x1) x1 = k[i].x + k[i].w;
                if (k[i].y + k[i].h > y1) y1 = k[i].y + k[i].h;
            }
            long dead = 0;
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++)
                    if (keyAt(k, n, x, y, 6) < 0) dead++;
            ck("no dead pixel inside the keyboard's outline", dead == 0);
            ck("a press well clear of it resolves to nothing",
               keyAt(k, n, s.w / 2, top - 30, 6) < 0);
        }
    }

    suite("Any reasonable band, not just today's");
    {
        // The screens above are the device as it is now. The invariants are
        // meant to hold for whatever band the readout and BACK end up leaving,
        // so sweep it rather than trust two numbers.
        bool ok = true;
        for (const Screen& s : SCREENS)
            for (int top = 30; top <= 70; top += 4)
                for (int bot = s.h - 60; bot <= s.h - 20; bot += 4) {
                  for (int ext = 0; ext < 2; ext++) {
                    const uint8_t n = layout(s.w, top, bot, k, ext != 0);
                    for (uint8_t i = 0; i < n; i++) {
                        if (k[i].x < 0 || k[i].x + k[i].w > s.w || k[i].y < 0) ok = false;
                        for (uint8_t j = i + 1; j < n; j++) if (overlap(k[i], k[j])) ok = false;
                    }
                    const int mi = find(k, n, ext ? '\'' : 'M'), bi = find(k, n, BKSP);
                    if (mi < 0 || bi < 0 || k[bi].x - (k[mi].x + k[mi].w) != BKSP_GAP) ok = false;
                  }
                }
        ck("on screen, disjoint, and M clear of backspace throughout", ok);
    }

    suite("A single wild sample on release is ignored");
    {
        TouchFilter f;
        f.down(100, 100);
        f.move(102, 101);
        ck("an ordinary slide is followed", f.x == 102 && f.y == 101);
        f.move(260, 20);                          // pressure dropping
        ck("one wild sample does not move it", f.x == 102 && f.y == 101);
    }

    suite("A bad press sample does not lock the anchor");
    {
        // The press itself lied: the finger is really at 200,150.
        TouchFilter f;
        f.down(20, 20);
        f.move(200, 150);
        f.move(201, 151);
        ck("two agreeing samples are not enough yet", f.x == 20 && f.y == 20);
        f.move(202, 150);
        ck("the third moves the anchor to the finger", f.x == 202 && f.y == 150);
        f.move(205, 152);
        ck("and from there it follows normally", f.x == 205 && f.y == 152);
    }

    suite("Wild samples that disagree never add up");
    {
        TouchFilter f;
        f.down(100, 100);
        f.move(300, 10);
        f.move(10, 230);
        f.move(300, 200);
        f.move(20, 20);
        ck("scattered garbage leaves the anchor alone", f.x == 100 && f.y == 100);
    }

    for (const Screen& s : SCREENS) { ruBoardChecks(s, false); ruBoardChecks(s, true); }
    return report();
}
