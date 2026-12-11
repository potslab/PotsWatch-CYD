// PotsWatch — what the speaker says, without the hardware that says it.
//
// The synthesis used to live inside sound.cpp, next to the I2S driver, which
// meant the only machine that could render a cue was a board with a speaker
// attached. Moving it here lets test/sound_cues_test.cpp run the exact same
// recipes on a desktop and write them out as WAVs, so "does this cue still
// read at the CYD's 8 kHz" is a question with a checked answer rather than
// an assumption, and "are two cues actually different" is measured instead
// of asserted in a comment.
//
// src/sound.cpp owns everything with a wire on it: the DAC, the codec, the
// amplifier, the FreeRTOS task. It asks a Player for one chunk at a time.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "sound.h"

#if SQW_AUDIO

namespace SoundSynth {

constexpr int CHUNK       = 256;   // frames per next() call: 32 ms at 8 kHz
constexpr int MAX_PARTS   = 8;     // parts a single cue may have
constexpr int MAX_ECHO_MS = 190;   // the longest delay any cue names

enum : uint8_t { TONE = 0, NOISE, VOICE, BELL, AIR };
enum : uint8_t { SQ = 0, TRI, SIN, SAW };
enum : uint8_t { WITH = 1, COS = 2 };
enum : uint8_t { V_END = 0, OO, OH, AH, UH, EH, EE, IH, MM };

// A sound is a short list of parts, played one after another unless a part
// is marked WITH, which starts it together with the part before (a clank
// under a spring); `off` nudges a part's start by that many ms, `gap` is
// silence after it. Every part has an attack (a, ms), a level held until h
// percent of the way (or a ringing fade, for a bell), a level lv in percent,
// and COS for a rounded fade instead of a straight one. The kinds:
//
//   TONE   a wave gliding through the pitches p[] (Hz, 0 = unused), with an
//          optional wobble: k0 depth, k1 rate (Hz), k2 the ms it fades over
//   NOISE  the first Sound Lab's low-passed noise burst
//   VOICE  a throat buzzing through the pitches p[], shaped by the mouth
//          vowels v[]: k0 mouth size (under 1 = a bigger creature, 0 = 1),
//          k1 breath, k2 an "h" at the start (ms), k3 vibrato depth
//   BELL   two-operator FM, carrier p[0]: k0 the modulator's ratio, k1 its
//          brightness, k2 the ring (ms), k3 how fast the brightness goes, as a
//          share of the ring (0 = half)
//   AIR    noise through a band-pass gliding through the centres p[], k0 = Q
struct Part {
    uint8_t  kind, wave, flags;
    int16_t  off;
    uint16_t ms, gap;
    uint8_t  a, h, lv;
    uint16_t p[4];
    uint8_t  v[4];
    float    k[4];
};

// The echo, as a share of the dry signal mixed back in, and how much of the
// echo returns to the line. Both are per cue: the whoop through the trees
// wants a long one, a spring wants none.
struct Cue { const Part* p; uint8_t n; uint16_t echoMs; float fb, mix, gain; };

// One part's oscillator and filter state, carried from one chunk of the
// output to the next. Rendering a cue a chunk at a time is what keeps the CYD
// alive: the whole mix for the longest cue is ~19000 floats at 8 kHz, and by
// the first loop that board has 12 KB of fragmented heap with no contiguous
// kilobyte in it. Chunked, the longest cue costs the same 1 KB window every
// other cue does.
//
// Every part carries its own generator, seeded the way the whole-buffer
// renderer seeded it: the same noise sequence, the same filters, the same
// phase where the part starts. The one thing that is not identical to the old
// code is the ORDER two overlapping noise parts draw from a shared stream --
// the old renderer finished one before starting the next. Noise is noise: the
// cue is the same to the ear, and this is the version that runs on a board
// with 12 KB free.
struct Ctx {
    uint32_t lcg;
    uint32_t rng;
    float    ph, prev, jit, lp;
    // Only three bands are ever run (renderVoice uses three, renderAir one),
    // but bpSet writes four coefficients, so the row is four wide.
    float    c[3][4], z[3][4];
    void reset(uint32_t seed) { for (size_t i = 0; i < sizeof *this; i++) ((uint8_t*)this)[i] = 0; lcg = rng = seed; }
    float noise() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 8388608.0f - 1.0f; }
};

// One cue, being played. The caller supplies the rate (the CYD's DAC path runs
// at 8 kHz, everything else at 16) and the echo line, because where that line
// lives differs per board and only the caller knows: .bss on the CYDs, PSRAM
// on the boards that have it.
class Player {
public:
    // Lays out the cue and gets ready to render it. `vol` is 0..1 already
    // squared by the caller (the ear hears loudness on a curve). echoCap is
    // how many floats `echo` holds; a cue asking for more is clamped rather
    // than trusted, and a shorter echo is a wrong cue, not a crash.
    bool begin(Sound::Id id, uint32_t rate, float vol, float* echo, int echoCap);
    // Renders the next chunk into an internal buffer and returns it, or
    // nullptr once the cue is done. `*frames` is set to how many samples it
    // holds. Handing out the internal buffer rather than taking one is what
    // keeps a 1 KB scratch array out of the firmware's .bss twice over.
    const float* next(int* frames);
    int total() const { return _total; }

private:
    const Cue* _snd = nullptr;
    uint32_t _rate = 0;
    int      _parts = 0, _start[MAX_PARTS] = { 0 };
    int      _total = 0, _at = 0;
    float    _vol = 0, _gain = 1, _fb = 0, _mix = 0;
    float*   _echo = nullptr;
    int      _D = 0, _li = 0;
    float    _chunk[CHUNK];
    Ctx      _ctx[MAX_PARTS];
};

// The cue table, so a caller can walk it (the tests do; nothing on the board
// needs to).
const Cue& cue(Sound::Id id);
uint16_t cueMs(Sound::Id id);          // how long the cue runs, echo included

}  // namespace SoundSynth

#endif  // SQW_AUDIO
