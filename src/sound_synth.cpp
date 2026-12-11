// PotsWatch — the cue table and the synth behind it. See sound_synth.h.
//
// Nothing here touches hardware: no I2S, no codec, no DAC, no task. That is
// the point -- this file is compiled into the tests as well as the firmware,
// so the cues that go out of the speaker are the cues that were rendered on a
// desktop first.
//
// Sound Lab 2 (2026-10-14) rendered these same recipes in the browser, sample
// for sample, and the picks below are the owner's. The ones kept from the
// first Sound Lab (2026-10-11) are written with BEEP and sound as before.
#include "sound_synth.h"

#if SQW_AUDIO
#include <math.h>
#include <string.h>

namespace SoundSynth {

// ---- the cues --------------------------------------------------------------
// Sound Lab 4 (2026-11-05): the droid's voice.
//
// The set was built out of beeps -- clean sines and bells, one per event --
// and it read as a smoke alarm with a vocabulary. What it is meant to read as
// is the little machine from the film: something that TALKS, in one-word
// phrases, in a voice slightly too big for its body, and moves on servos you
// can hear before and after every word. So the grammar here has three pieces
// and no more:
//
//   SAY   a word. The throat renderer, a small mouth, the pitch gliding
//         through the syllables, the robot's own vibrato on top. A word that
//         ends higher than it began is a question; one that ends lower is an
//         answer, or a complaint.
//   SERVO movement. Filtered air sweeping between two centres -- never a
//         clean tone, because a motor that hums in tune is a synthesiser and
//         the whole point is that this thing is mechanical.
//   and the old TONE/BELL/AIR voices stay for everything that is NOT the
//         droid speaking: a shutter, a doorbell, a tracker's ping, a splash.
//         That is the world, and the world does not sound like the robot.
#define BEEP(f, to, ms, w, gap) { TONE, w, 0, 0, ms, gap, 4, 60, 100, { f, to } }
// A word, one pitch and vowel per syllable. The mouth (k0) under 1 is what
// makes it a creature the size of a lunchbox rather than a person, and a
// little vibrato (k3) is what makes a throat sound like a speaker.
#define SAY3(ms, gap, p0, p1, p2, v0, v1, v2) \
    { VOICE, 0, COS, 0, ms, gap, 14, 70, 100, { p0, p1, p2 }, { v0, v1, v2 }, { 0.76f, 0.10f, 0, 0.020f } }
#define SAY2(ms, gap, p0, p1, v0, v1) \
    { VOICE, 0, COS, 0, ms, gap, 14, 70, 100, { p0, p1 }, { v0, v1 }, { 0.76f, 0.10f, 0, 0.020f } }
#define SAY1(ms, gap, p0, v0) \
    { VOICE, 0, COS, 0, ms, gap, 14, 70, 100, { p0 }, { v0 }, { 0.76f, 0.10f, 0, 0.020f } }
// A servo: one centre to another. Low level on purpose -- it is the noise a
// machine makes getting somewhere, not a sound in its own right.
#define SERVO(ms, gap, f0, f1, q) \
    { AIR, 0, 0, 0, ms, gap, 8, 55, 42, { f0, f1 }, {}, { q } }
// A new device: it looks up and says "huh?" -- which rises, so it is a
// question -- then "oh!", which falls, so it is not. Two words, and the pair
// is the whole droid in one gesture.
static const Part NEW_DEVICE[] = {
    SAY2(120, 40, 300, 470, UH, AH),
    SAY2(200, 0,  520, 360, OH, OO) };
// A toy in the air: the servo throws it, the droid is delighted.
static const Part THROW[]      = {
    SERVO(170, 0, 700, 2500, 2.6f),
    SAY2(190, 0, 330, 660, AH, EE) };
// It lands: a splat, then the wind going out of it.
static const Part LAND[]       = {
    { NOISE, 0, 0, 0, 30, 0, 4, 60, 100 },
    SAY2(150, 0, 210, 120, OH, UH) };
static const Part TOAST_POP[]  = { BEEP(200, 1800, 80, SQ, 0) };
#undef BEEP
// The Bigfoot whoop, twice, echoing through the trees.
static const Part WATCH_HIT[]  = {
    { VOICE, 0, COS, 0, 520, 120, 25, 70, 100, { 240, 300, 500 }, { OO, OO, OO, OH }, { 0, 0.12f } },
    { VOICE, 0, COS, 0, 560, 0,   25, 70, 100, { 240, 300, 520 }, { OO, OO, OO, OH }, { 0, 0.12f } } };
static const Part HEADS_UP[]   = {
    { VOICE, 0, COS, 0, 560, 0,   25, 70, 100, { 240, 300, 500 }, { OO, OO, OO, OH }, { 0, 0.12f } } };
// A toy winding down: a wobble that slows and sags.
static const Part LOW_BATT[]   = { { TONE, TRI, COS, 0, 650, 0, 5, 60, 100, { 520, 110 }, {}, { 0.12f, 9, 500 } } };
// A squad message. The one cue in the set built on somebody else's
// signature, and deliberately so: this is the moment a phone would have made
// its tri-tone, and the ear has spent twenty years learning that shape. Three
// notes, rising, the third held -- but played on two round wooden bells (a low
// FM index makes them marimba, not the shrill bell the doorbell uses) and
// ANSWERED by the droid, which drops to its own "oh-ooh" underneath. The
// gesture is the phone's; the voice at the end is his, and the pair is what
// keeps it a PotsWatch sound rather than a notification borrowed whole.
static const Part MESSAGE[]    = {
    { BELL, 0, 0, 0, 170, 18, 2, 0, 100, { 587 }, {}, { 2.0f, 0.9f, 150 } },
    { BELL, 0, 0, 0, 170, 18, 2, 0, 100, { 784 }, {}, { 2.0f, 0.9f, 150 } },
    { BELL, 0, 0, 0, 190, 30, 2, 0, 100, { 988 }, {}, { 2.0f, 0.9f, 170 } },
    SAY2(230, 0, 560, 440, OH, OO) };
// Two wooden knocks on the cave door, then it looks up: "hmm?"
static const Part VISITOR[]    = {
    { AIR,  0,   0,    0, 35, 0,   1, 10, 120, { 950 }, {}, { 2.5f } },
    { TONE, SIN, WITH, 0, 50, 110, 1, 10, 70,  { 230, 150 } },
    { AIR,  0,   0,    0, 35, 0,   1, 10, 120, { 900 }, {}, { 2.5f } },
    { TONE, SIN, 0,    0, 55, 90, 1, 10, 70,  { 220, 140 } },
    SAY2(180, 0, 260, 400, MM, UH) };
// A doorstop spring: one flick, and it wobbles down.
static const Part CLIPPY[]     = { { TONE, SIN, 0, 0, 380, 0, 2, 15, 100, { 420 }, {}, { 0.35f, 17, 150 } } };
// A round slide with a short echo, up for the cable and down without it.
static const Part PLUG_IN[]    = { { TONE, TRI, COS, 0, 260, 0, 10, 50, 100, { 220, 880 } } };
static const Part UNPLUG[]     = { { TONE, TRI, COS, 0, 300, 0, 10, 50, 100, { 880, 220 } } };
// T0@$TY lands: a tin box on the counter, and the droid winces.
static const Part LAND_TOASTER[] = {
    { AIR,  0,   0,    0,  25,  0, 1, 10, 80,  { 2400 }, {}, { 3 } },
    { BELL, 0,   WITH, 0,  360, 0, 2, 0,  100, { 620 },  {}, { 2.76f, 2.5f, 180 } },
    SAY2(160, 0, 260, 200, IH, UH) };
// The yeti lands: big and grumpy, "OOF." out loud.
static const Part LAND_YETI[]  = {
    { TONE,  SIN, 0,          0, 100, 0, 1, 15, 90,  { 100, 36 } },
    { VOICE, 0,   WITH | COS, 0, 300, 0, 8, 50, 100, { 110, 98, 80 }, { OH, OO }, { 0.85f, 0.25f } } };

// ---- detection cues --------------------------------------------------------
// Sound Lab 3 (2026-11-04): one cue per DetectionType. What was caught is in
// the sound itself, so the ear reads it before the eyes reach the screen.
// Everything sits under ~3.5 kHz; the CYD's 8 kHz DAC path keeps all of it.
//
// The droid's grammar, so the sixteen cues read as one language rather than
// sixteen noises: a chirp that RISES and holds is cheerful and means "there
// it is"; a glide that FALLS is a complaint; a locked vibrato (the 25-45 Hz
// wobble) is the robot voice itself; the shutter is every camera's first
// syllable, which is what keeps the camera family recognisable while the tail
// says WHICH camera; and a bell is anything that rings -- a door, a shop
// beacon, a pair of glasses winking.
#define BEEP(f, to, ms, w, gap) { TONE, w, 0, 0, ms, gap, 4, 60, 100, { f, to } }
// A droid chirp: a fast glide with the robot's vibrato on it.
#define CHIRP(a, b, ms, gap, vib) \
    { TONE, SIN, 0, 0, ms, gap, 2, 70, 100, { a, b }, {}, { 0.05f, vib } }
// The shutter every camera opens with, 18 ms of filtered air. A macro rather
// than a const Part: an array initialised from a const object needs a runtime
// copy, and these tables are meant to be in flash before setup() runs.
#define CAM_CLICK { NOISE, 0, 0, 0, 18, 40, 1, 30, 90 }

// FLOCK: a fixed camera on a pole, patient. The shutter, a rising "there",
// then one low square that says it is not going anywhere.
static const Part DET_FLOCK[] = {
    CAM_CLICK,
    CHIRP(520, 780, 150, 40, 30),
    BEEP(392, 0, 130, SQ, 0) };
// AXON: worn on a person, official. The shutter, two heavy low thuds of boot
// on gravel, and a short descending "yes sir".
static const Part DET_AXON[] = {
    CAM_CLICK,
    { TONE, SQ, 0, 0, 70, 30, 2, 55, 55, { 165 } },
    { TONE, SQ, 0, 0, 70, 45, 2, 55, 55, { 139 } },
    CHIRP(660, 440, 110, 0, 22) };
// META: glasses -- a short jazz phrase: one muted chord struck soft and
// let ring (three sines a third apart, WITH), then a soft top note. Muted
// because the glasses are not announcing themselves; jazz because they are
// lifestyle, not surveillance.
static const Part DET_META[] = {
    { TONE, SIN, COS, 0, 260, 30, 10, 60, 80, { 392 } },
    { TONE, SIN, COS, WITH, 0, 260, 10, 60, 70, { 494 } },
    { TONE, SIN, COS, WITH, 0, 260, 10, 60, 70, { 587 } },
    BEEP(988, 0, 120, SIN, 0) };
// SKIMMER: a card dragged through a slot (air sweeping up), then the growl of
// what it is actually there to do.
static const Part DET_SKIMMER[] = {
    { AIR,  0, 0, 0,  95, 25, 2, 40, 95, { 700, 2600 }, {}, { 4 } },
    { TONE, SAW, 0, 0, 190, 0, 6, 50, 65, { 180, 120 }, {}, { 0.09f, 26 } } };
// AIRTAG: an Apple tag -- soft marimba: low-index FM bells (round, wooden,
// never shrill) stepping up, so it reads as a friendly tag and not an alarm.
static const Part DET_AIRTAG[] = {
    { BELL, 0, 0, 0, 180, 25, 4, 0, 100, { 1319 }, {}, { 2.0f, 0.9f, 150 } },
    { BELL, 0, 0, 0, 180, 25, 4, 0, 100, { 1568 }, {}, { 2.0f, 0.9f, 150 } },
    { BELL, 0, 0, 0, 240, 0,  4, 0, 100, { 2093 }, {}, { 2.0f, 0.9f, 190 } } };
// DRONE: a rotor winding up with a flutter in it.
static const Part DET_DRONE[] = {
    { TONE, SAW, COS, 0, 520, 0, 30, 60, 70, { 150, 620 }, {}, { 0.25f, 14 } } };
// ALPR: a plate reader, so the tail is the sweep of it reading -- air gliding
// up fast with a narrow Q, then the "got one" blip it always follows with.
static const Part DET_ALPR[] = {
    CAM_CLICK,
    { AIR, 0, 0, 0, 120, 25, 2, 55, 90, { 900, 2400 }, {}, { 7 } },
    BEEP(1568, 0, 130, SIN, 0) };
// CAMERA: the plain one -- a muted double shutter (two soft clicks) with
// the film-advance drag under the second, then one soft ping. Muted level
// and envelope on purpose: a camera you have to strain to hear is the point.
static const Part DET_CAMERA[] = {
    CAM_CLICK,
    CAM_CLICK,
    { AIR, 0, 0, 0, 90, 20, 3, 45, 55, { 700, 1400 }, {}, { 3.0f } },
    BEEP(1760, 0, 140, SIN, 0) };
// SAMSUNG_TAG: two mid pings, then the one that says "and a plus".
static const Part DET_SAMTAG[] = {
    BEEP(1760, 0, 50, SIN, 55), BEEP(1760, 0, 50, SIN, 55), BEEP(2349, 0, 70, SIN, 0) };
// GOOGLE_TAG: at four to a car park, so the busiest cue -- four quick pings
// climbing, over almost before it starts.
static const Part DET_GOOGLE[] = {
    BEEP(1319, 0, 40, SIN, 35), BEEP(1568, 0, 40, SIN, 35),
    BEEP(1760, 0, 40, SIN, 35), BEEP(2093, 0, 75, SIN, 0) };
// TILE: two pings like the others, then the one that drops. Its own signature
// idea, and the easiest of the four trackers to tell in the dark.
static const Part DET_TILE[] = {
    BEEP(2093, 0, 50, SIN, 55), BEEP(2093, 0, 50, SIN, 55), BEEP(1397, 0, 90, SIN, 0) };
// RING: a doorbell, so it is a doorbell -- the two-note ding-dong, E then C.
static const Part DET_RING[] = {
    { BELL, 0, 0, 0, 420, 45, 3, 0, 100, { 659 }, {}, { 2.4f, 1.2f, 380 } },
    { BELL, 0, 0, 0, 620, 0,  3, 0, 100, { 523 }, {}, { 2.4f, 1.2f, 520 } } };
// DEAUTH: an attack on the air -- three harsh growls, getting lower.
static const Part DET_DEAUTH[] = {
    BEEP(220, 180, 90, SAW, 55), BEEP(220, 180, 90, SAW, 55), BEEP(247, 165, 120, SAW, 0) };
// EVILTWIN: the joke is the name -- the same tone, then the same tone again
// slightly out of tune and sagging. One of these is not the other.
static const Part DET_EVILTWIN[] = {
    BEEP(1046, 0, 120, SIN, 70),
    { TONE, SIN, 0, 0, 200, 0, 2, 70, 85, { 1046, 988 }, {}, { 0.012f, 9 } } };
// IBEACON: a shop beacon, patient and unhurried. Two soft tones, no alarm in
// them at all -- it is not doing anything to you, it is just counting you.
static const Part DET_IBEACON[] = {
    BEEP(880, 0, 120, SIN, 90), BEEP(1175, 0, 160, SIN, 0) };
// HACKER: a Flipper / pentest tool -- dolphin glissandos: a sine whistle
// sweeping up, then back down past where it started, with vibrato. Cheeky
// and unmistakably not a camera or a tag.
static const Part DET_HACKER[] = {
    CHIRP(900, 2100, 170, 30, 22),
    CHIRP(2100, 1200, 190, 0, 22) };
// RAVEN: a microphone on a pole. A low thump, the sound of something being
// heard, then one short rising ping -- the sensor reporting in.
static const Part DET_RAVEN[] = {
    BEEP(220, 0, 90, SIN, 0),
    BEEP(880, 0, 70, SIN, 60),
    BEEP(1320, 0, 60, SIN, 0) };
// SMART: a smart plug. The quietest cue in the set on purpose -- these are
// caught constantly and are almost never news. A relay clicking over (one
// dry tick of air), then a single soft note that does not fall and does not
// rise: a thing that is simply ON. Nothing in it asks the owner to look up.
static const Part DET_SMART[] = {
    { NOISE, 0, 0, 0, 12, 22, 1, 18, 55, { 2100 }, {}, { 2.4f } },
    BEEP(1046, 0, 110, SIN, 0) };
// A guest leaves: it turns to watch them go and says a drooping "oh..." --
// one word, sagging, the same vowel it greeted them with.
static const Part GUEST_LEAVE[] = {
    SERVO(120, 30, 1400, 800, 3.0f),
    SAY3(320, 0, 360, 300, 240, OH, OH, OO) };
// A Meshtastic or MeshCore message: it perks up -- "ooh?" -- and the servo
// turns. Deliberately lower and rounder than the squad's hello, so the two
// are instantly different things arriving.
static const Part MESH_MSG[] = {
    SAY2(110, 25, 280, 400, OO, UH),
    SAY1(150, 0,  330, OH) };
// A voice clip landed: it says "hello?" and turns to listen.
static const Part MS_VOICE[]   = {
    SAY2(150, 20, 320, 440, EH, OH),
    SERVO(80, 0, 1600, 1000, 3.4f) };
// An emote: a delighted "wee!" that climbs, with the servo kicking under it.
static const Part MS_EMOTE[]   = {
    SERVO(90, 0, 900, 2200, 2.8f),
    SAY2(200, 0, 400, 620, EE, EE) };
// An incoming voice call: the droid has an answerphone voice -- "hello,
// hello!" -- twice, the way it leans in and then leans in again.
static const Part MS_RING[]    = {
    SAY2(160, 90, 380, 520, EH, OH),
    SAY2(160, 0,  480, 380, OH, UH) };
// A hunt begins: the droid locks on -- the servo sweeps, then it says "ah!"
// and holds the pitch, which is what a lock sounds like in this vocabulary.
static const Part MS_HUNT[]    = {
    SERVO(200, 30, 400, 1800, 3.5f),
    SAY2(170, 0, 480, 640, AH, EE) };
// A squad member comes onto the screen: it looks up and says "hi!" -- two
// syllables, rising, the friendliest thing in the whole set. Triangle-ish
// softness comes from the mouth size, not from a bell.
static const Part SQUAD_IN[]   = {
    SAY2(150, 25, 340, 520, IH, EE),
    SAY1(130, 0,  620, EE) };
// And walks off it: the same word, sagging, quieter. Same family, opposite
// direction -- the pair is learned as one gesture.
static const Part SQUAD_OUT[]  = {
    SAY2(150, 25, 460, 320, EE, OH),
    SAY1(190, 0,  250, OO) };
// Ours went out. The other half of the phone idiom: where a phone plays a
// rising swoosh to say a message left, this is the same shape -- a short air
// sweep climbing, nothing else -- but quiet and short, because the sender is
// the one person who does not need telling twice. It is deliberately the
// plainest cue in the set: a confirmation, not an announcement.
static const Part MSG_OUT[]    = {
    { AIR, 0, 0, 0, 130, 0, 6, 70, 55, { 900, 2600 }, {}, { 3.0f } } };
// And an emote of ours is on its way: two quick servos, the droid clearing
// its throat before it acts. Cheerful, tiny, and impossible to confuse with
// the incoming emote's "wee!" -- that one climbs and says a word, this one is
// only mechanism.
static const Part EMOTE_OUT[]  = {
    SERVO(70, 25, 700, 1500, 3.4f),
    SERVO(70, 0, 1500, 1000, 3.4f) };

// DET_UNKNOWN: the neutral fallback -- two plain rising beeps, nothing
// claimed about what was seen. UNKNOWN and out-of-range types land here.
static const Part DET_UNKNOWN[] = {
    BEEP(660, 0, 70, TRI, 45), BEEP(880, 0, 100, TRI, 0) };
// DET_LORAWAN: a far-off network taking its time -- one slow low chirp,
// then a single soft bell, like a meter answering once an hour.
static const Part DET_LORAWAN[] = {
    CHIRP(300, 520, 240, 60, 12),
    { BELL, 0, 0, 0, 320, 0, 3, 0, 85, { 1046 }, {}, { 2.0f, 0.8f, 240 } } };
// DET_MINE: the owner's own name matched -- a bright little rise and a
// happy blip: theirs, not a stranger's.
static const Part DET_MINE[] = {
    CHIRP(700, 1400, 140, 30, 20),
    BEEP(1568, 0, 120, SIN, 0) };
// DET_LISTENER: a microphone that is meant to be found -- air sweeping up
// and back down (somebody bolting awake), then one soft, patient tone.
static const Part DET_LISTENER[] = {
    { AIR, 0, 0, 0, 220, 30, 3, 50, 80, { 700, 2400, 900 }, {}, { 3.0f } },
    BEEP(880, 0, 160, SIN, 0) };
// Wardrive trio, same recipes as src/sound.cpp: the GPS fix is two rising
// beeps, losing it a falling slide, and a row written to the log is a soft
// tick at a low gain -- it may fire hundreds of times an hour.
static const Part WD_FIX[]     = { BEEP(880, 0, 70, TRI, 30), BEEP(1320, 0, 110, TRI, 0) };
static const Part WD_LOST[]    = { BEEP(660, 220, 320, TRI, 0) };
static const Part WD_TICK[]    = { BEEP(1800, 0, 14, SIN, 0) };

#define SND(a) a, (uint8_t)(sizeof(a) / sizeof(a[0]))
// Indexed by name, not by position: a cue added to the enum in the middle
// used to shift every sound after it, which played the wrong cue and looked
// like a broken oscillator. A designated index cannot be off by one, and a
// cue somebody forgot to write is silence rather than somebody else's sound.
// (Designated array initialisers are a GCC/Clang extension in C++17; both
// toolchains this tree builds with take them.)
static const Cue SOUNDS[(int)Sound::Id::COUNT] = {
    [(int)Sound::Id::NEW_DEVICE]      = { SND(NEW_DEVICE), 0, 0, 0, 2.0f },
    [(int)Sound::Id::WATCH_HIT]       = { SND(WATCH_HIT), 190, 0.38f, 0.45f, 0.75f },
    [(int)Sound::Id::LOW_BATTERY]     = { SND(LOW_BATT) },
    [(int)Sound::Id::MESSAGE]         = { SND(MESSAGE), 0, 0, 0, 1.45f },
    [(int)Sound::Id::VISITOR]         = { SND(VISITOR), 70, 0.2f, 0.25f, 2.2f },
    [(int)Sound::Id::THROW]           = { SND(THROW), 0, 0, 0, 1.35f },
    [(int)Sound::Id::LAND]            = { SND(LAND), 0, 0, 0, 1.55f },
    [(int)Sound::Id::CLIPPY]          = { SND(CLIPPY) },
    [(int)Sound::Id::TOAST_POP]       = { SND(TOAST_POP), 0, 0, 0, 1.35f },
    [(int)Sound::Id::PLUG_IN]         = { SND(PLUG_IN), 90, 0.3f, 0.35f, 1.7f },
    [(int)Sound::Id::UNPLUG]          = { SND(UNPLUG), 90, 0.3f, 0.35f, 1.7f },
    [(int)Sound::Id::LAND_TOASTER]    = { SND(LAND_TOASTER), 0, 0, 0, 1.6f },
    [(int)Sound::Id::LAND_YETI]       = { SND(LAND_YETI), 0, 0, 0, 1.25f },
    [(int)Sound::Id::HEADS_UP]        = { SND(HEADS_UP), 190, 0.38f, 0.45f, 0.75f },
    [(int)Sound::Id::WD_FIX]          = { SND(WD_FIX) },
    [(int)Sound::Id::WD_LOST]         = { SND(WD_LOST) },
    [(int)Sound::Id::WD_TICK]         = { SND(WD_TICK), 0, 0, 0, 0.35f },
    [(int)Sound::Id::DET_UNKNOWN]     = { SND(DET_UNKNOWN) },
    [(int)Sound::Id::DET_FLOCK]       = { SND(DET_FLOCK) },
    [(int)Sound::Id::DET_AXON]        = { SND(DET_AXON), 0, 0, 0, 1.2f },
    [(int)Sound::Id::DET_META]        = { SND(DET_META), 0, 0, 0, 1.35f },
    [(int)Sound::Id::DET_SKIMMER]     = { SND(DET_SKIMMER), 0, 0, 0, 1.25f },
    [(int)Sound::Id::DET_RAVEN]       = { SND(DET_RAVEN), 0, 0, 0, 1.2f },
    [(int)Sound::Id::DET_AIRTAG]      = { SND(DET_AIRTAG) },
    [(int)Sound::Id::DET_DRONE]       = { SND(DET_DRONE), 0, 0, 0, 2.4f },
    [(int)Sound::Id::DET_ALPR]        = { SND(DET_ALPR), 0, 0, 0, 1.05f },
    [(int)Sound::Id::DET_CAMERA]      = { SND(DET_CAMERA) },
    [(int)Sound::Id::DET_SAMSUNG_TAG] = { SND(DET_SAMTAG) },
    [(int)Sound::Id::DET_GOOGLE_TAG]  = { SND(DET_GOOGLE) },
    [(int)Sound::Id::DET_TILE]        = { SND(DET_TILE), 0, 0, 0, 1.1f },
    [(int)Sound::Id::DET_RING]        = { SND(DET_RING), 0, 0, 0, 1.25f },
    [(int)Sound::Id::DET_DEAUTH]      = { SND(DET_DEAUTH), 0, 0, 0, 1.7f },
    [(int)Sound::Id::DET_EVILTWIN]    = { SND(DET_EVILTWIN) },
    [(int)Sound::Id::DET_IBEACON]     = { SND(DET_IBEACON) },
    [(int)Sound::Id::DET_HACKER]      = { SND(DET_HACKER) },
    [(int)Sound::Id::DET_LORAWAN]     = { SND(DET_LORAWAN) },
    [(int)Sound::Id::DET_MINE]        = { SND(DET_MINE) },
    [(int)Sound::Id::DET_LISTENER]    = { SND(DET_LISTENER) },
};
#undef BEEP
#undef CHIRP
#undef CAM_CLICK
#undef SND

const Cue& cue(Sound::Id id) {
    const int i = (int)id;
    return (i >= 0 && i < (int)Sound::Id::COUNT) ? SOUNDS[i] : SOUNDS[0];
}

// ---- rendering -------------------------------------------------------------
static const float TAU_F = 6.2831853f;

// Mouth shapes: the three loudest resonances of a throat, in Hz, and their widths.
static const uint16_t VOWEL[][3] = {
    { 0, 0, 0 }, { 300, 870, 2240 }, { 570, 840, 2410 }, { 730, 1090, 2440 }, { 640, 1190, 2390 },
    { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 390, 1990, 2550 }, { 260, 1050, 2200 } };
static const float BANDW[3] = { 80, 110, 160 };
static const float FORM[3]  = { 1.0f, 0.55f, 0.28f };

// A band-pass with a peak of exactly 1 (the Audio EQ Cookbook's), for the
// mouth and for filtered air. c = b0, b2, a1, a2; z = x1, x2, y1, y2.
static void bpSet(float* c, float f, float bw, uint32_t rate) {
    if (f > rate * 0.45f) f = rate * 0.45f;
    const float w = TAU_F * f / (float)rate, q = fmaxf(0.5f, f / bw), al = sinf(w) / (2 * q), a0 = 1 + al;
    c[0] = al / a0; c[1] = -al / a0; c[2] = -2 * cosf(w) / a0; c[3] = (1 - al) / a0;
}
static float bpRun(const float* c, float* z, float x) {
    const float y = c[0] * x + c[1] * z[1] - c[2] * z[2] - c[3] * z[3];
    z[1] = z[0]; z[0] = x; z[3] = z[2]; z[2] = y;
    return y;
}

// How many points a list holds: pitches end at the first 0, vowels at V_END.
static int pts(const uint16_t* p) { int n = 0; while (n < 4 && p[n]) n++; return n ? n : 1; }
static int pts(const uint8_t* v)  { int n = 0; while (n < 4 && v[n]) n++; return n ? n : 1; }
// Glide along the points, u = 0..1 through the part, in equal musical steps.
static float along(const uint16_t* p, float u) {
    const int n = pts(p);
    if (n == 1) return (float)p[0];
    const float x = u * (n - 1);
    const int i = x >= n - 1 ? n - 2 : (int)x;
    return (float)p[i] * powf((float)p[i + 1] / (float)p[i], x - i);
}

struct Voice {  // the rate-dependent bits, passed rather than global
    uint32_t rate;
    int attackFrames(const Part& st) const { const int a = st.a * (int)rate / 1000; return a > 0 ? a : 1; }
};

// Attack, then level until h percent of the way, then down to nothing.
static float envLin(const Voice& v, const Part& st, int n, int N) {
    const int a = v.attackFrames(st), h = N * st.h / 100;
    if (n < a) return (float)n / a;
    if (n < h) return 1.0f;
    const float r = (float)(N - n) / (float)(N - h);
    return (st.flags & COS) ? 0.5f - 0.5f * cosf(3.1415927f * r) : r;
}
// Attack, then a ring that dies away, with a short fade at the very end.
static float envRing(const Voice& v, const Part& st, int n, int N, float ringS) {
    const int a = v.attackFrames(st), tail = (int)v.rate * 12 / 1000;
    if (n < a) return (float)n / a;
    float e = expf(-(float)(n - a) / (float)v.rate / ringS);
    if (n > N - tail) e *= (float)(N - n) / tail;
    return e;
}

static void renderTone(const Voice& v, const Part& st, Ctx& x, float* out, int n0, int n1, int N) {
    const float lv = st.lv / 100.0f, rate = (float)v.rate;
    for (int n = n0; n < n1; n++) {
        const float t = (float)n / rate;
        float f = along(st.p, (float)n / N);
        if (st.k[0] > 0) f *= 1 + st.k[0] * sinf(TAU_F * st.k[1] * t) * (st.k[2] > 0 ? expf(-t * 1000 / st.k[2]) : 1);
        float s;
        if (st.kind == NOISE) {
            x.lcg = x.lcg * 1664525u + 1013904223u;
            x.lp += 0.25f * (((int32_t)(x.lcg >> 8) / 8388608.0f) - 1.0f - x.lp);   // one-pole low-pass
            s = x.lp * 0.9f;
        } else switch (st.wave) {
            case SQ:  s = x.ph < 0.5f ? 0.35f : -0.35f; break;
            case TRI: s = (x.ph < 0.5f ? (x.ph * 4.0f - 1.0f) : (3.0f - x.ph * 4.0f)) * 0.7f; break;
            case SIN: s = sinf(x.ph * TAU_F) * 0.7f; break;
            default:  s = (x.ph * 2.0f - 1.0f) * 0.4f; break;
        }
        out[n - n0] += s * envLin(v, st, n, N) * lv;
        x.ph += f / rate;
        if (x.ph >= 1.0f) x.ph -= 1.0f;
    }
}

// A throat: a Rosenberg glottal pulse at the pitch, its slope (what the mouth
// hears) through three resonances that glide between the vowels, plus breath.
static void renderVoice(const Voice& v, const Part& st, Ctx& x, float* out, int n0, int n1, int N) {
    const float sz = st.k[0] > 0 ? st.k[0] : 1.0f, br = st.k[1], vd = st.k[3], lv = st.lv / 100.0f;
    const float rate = (float)v.rate;
    const int h0 = (int)(st.k[2] * rate / 1000);
    const int nv = pts(st.v);
    for (int n = n0; n < n1; n++) {
        const float u = (float)n / N, t = (float)n / rate;
        x.jit += (x.noise() * 0.5f - x.jit) * 0.02f;
        const float f0 = along(st.p, u) * (1 + 0.012f * sinf(TAU_F * 5.2f * t) + 0.01f * x.jit + vd * sinf(TAU_F * 6 * t));
        x.ph += f0 / rate;
        if (x.ph >= 1.0f) x.ph -= 1.0f;
        const float pu = x.ph < 0.4f ? 0.5f - 0.5f * cosf(3.1415927f * x.ph / 0.4f)
                       : x.ph < 0.56f ? cosf(1.5707963f * (x.ph - 0.4f) / 0.16f) : 0.0f;
        float e = (pu - x.prev) * rate / (f0 * 7.85f);
        x.prev = pu;
        const float hs = n < h0 ? 1.0f - (float)n / h0 : 0.0f;    // the h of "hey"
        e = e * (1 - hs * 0.85f) + x.noise() * (br * 0.35f + hs * 0.9f);
        if ((n & 15) == 0) {
            const float vx = u * (nv - 1);
            const int i = nv < 2 ? 0 : (vx >= nv - 1 ? nv - 2 : (int)vx);
            const float fr = vx - i;
            const uint16_t* A = VOWEL[st.v[i]];
            const uint16_t* B = VOWEL[st.v[nv < 2 ? i : i + 1]];
            for (int k = 0; k < 3; k++) bpSet(x.c[k], (A[k] + (B[k] - A[k]) * fr) * sz, BANDW[k], v.rate);
        }
        float y = 0;
        for (int k = 0; k < 3; k++) y += bpRun(x.c[k], x.z[k], e) * FORM[k];
        out[n - n0] += y * 1.7f * envLin(v, st, n, N) * lv;
    }
}

static void renderBell(const Voice& v, const Part& st, float* out, int n0, int n1, int N) {
    const float fc = st.p[0], fm = fc * st.k[0], I = st.k[1], ring = st.k[2] / 1000.0f;
    const float ie = ring * (st.k[3] > 0 ? st.k[3] : 0.5f), lv = st.lv / 100.0f;
    for (int n = n0; n < n1; n++) {
        const float t = (float)n / (float)v.rate;
        const float s = sinf(TAU_F * fc * t + I * expf(-t / ie) * sinf(TAU_F * fm * t));
        out[n - n0] += s * 0.55f * envRing(v, st, n, N, ring) * lv;
    }
}

static void renderAir(const Voice& v, const Part& st, Ctx& x, float* out, int n0, int n1, int N) {
    const float q = st.k[0] > 0 ? st.k[0] : 1.0f, lv = st.lv / 100.0f;
    for (int n = n0; n < n1; n++) {
        if ((n & 15) == 0) { const float fc = along(st.p, (float)n / N); bpSet(x.c[0], fc, fc / q, v.rate); }
        out[n - n0] += bpRun(x.c[0], x.z[0], x.noise()) * 1.4f * envLin(v, st, n, N) * lv;
    }
}

// ---- the player ------------------------------------------------------------
bool Player::begin(Sound::Id id, uint32_t rate, float vol, float* echo, int echoCap) {
    _snd = &cue(id);
    if (!_snd->p || !_snd->n) return false;      // a cue nobody wrote: silence
    _rate = rate;
    _vol = vol;
    _gain = _snd->gain > 0 ? _snd->gain : 1.0f;
    _parts = _snd->n < MAX_PARTS ? _snd->n : MAX_PARTS;

    // Lay the parts out in time, the way the Lab did.
    int t = 0, last = 0;
    for (int i = 0; i < _parts; i++) {
        const Part& st = _snd->p[i];
        _start[i] = ((st.flags & WITH) ? last : t) + st.off;
        last = _start[i];
        if (_start[i] + st.ms + st.gap > t) t = _start[i] + st.ms + st.gap;
    }
    _total = (t + _snd->echoMs * 6 + 30) * (int)rate / 1000;
    _at = 0;

    _D = 0; _li = 0; _echo = nullptr;
    _fb = _snd->fb; _mix = _snd->mix;
    if (_snd->echoMs && echo && echoCap > 0) {
        int D = _snd->echoMs * (int)rate / 1000;
        // Clamped, not trusted: a cue asking for more than the line holds
        // would otherwise write past the end of it. A shorter echo is a wrong
        // cue; a scribbled-over .bss is a crash.
        if (D > echoCap) D = echoCap;
        if (D > 0) {
            _D = D; _echo = echo;
            memset(_echo, 0, (size_t)D * sizeof(float));
        }
    }

    // Each part keeps its own oscillator, filter and noise state from one
    // chunk to the next. The noise generators restart at the part's own start,
    // exactly as the whole-buffer renderer restarted them.
    for (int i = 0; i < _parts; i++) {
        const Part& st = _snd->p[i];
        const uint32_t seed = st.kind == VOICE ? 777u : st.kind == AIR ? 4242u : 0x5EED1234u;
        _ctx[i].reset(seed);
    }
    return true;
}

const float* Player::next(int* frames) {
    *frames = 0;
    if (!_snd || _at >= _total) return nullptr;
    int n = _total - _at;
    if (n > CHUNK) n = CHUNK;

    memset(_chunk, 0, (size_t)n * sizeof(float));
    const Voice v{ _rate };
    for (int i = 0; i < _parts; i++) {
        const Part& st = _snd->p[i];
        const int a = _start[i] * (int)_rate / 1000, N = st.ms * (int)_rate / 1000;
        // The slice of this part that lands in this chunk of the output.
        const int lo = a > _at ? a : _at;
        const int hi = (a + N) < (_at + n) ? (a + N) : (_at + n);
        if (lo >= hi) continue;
        float* dst = _chunk + (lo - _at);
        switch (st.kind) {
            case VOICE: renderVoice(v, st, _ctx[i], dst, lo - a, hi - a, N); break;
            case BELL:  renderBell(v, st, dst, lo - a, hi - a, N);           break;
            case AIR:   renderAir(v, st, _ctx[i], dst, lo - a, hi - a, N);   break;
            default:    renderTone(v, st, _ctx[i], dst, lo - a, hi - a, N);  break;
        }
    }
    if (_D) {
        for (int i = 0; i < n; i++) {
            const float z = _echo[_li];
            _echo[_li] = _chunk[i] + z * _fb;
            _chunk[i] += z * _mix;
            if (++_li == _D) _li = 0;
        }
    }
    for (int i = 0; i < n; i++) {
        // A soft limiter: untouched under 0.7, then rounding off toward 1.
        const float x = _chunk[i] * _gain, a = fabsf(x);
        _chunk[i] = (a < 0.7f ? x : copysignf(0.7f + 0.3f * tanhf((a - 0.7f) / 0.3f), x)) * _vol;
    }
    _at += n;
    *frames = n;
    return _chunk;
}

uint16_t cueMs(Sound::Id id) {
    // Cues are laid out in ms and the longest field is a uint16_t, so the sum
    // has to be clamped rather than wrapped. Nothing in the table is near it.
    Player p;
    // begin() needs a rate and a volume; the layout it computes does not
    // depend on either, so a nominal 8 kHz is honest enough for a duration.
    if (!p.begin(id, 8000, 1.0f, nullptr, 0)) return 0;
    const long ms = (long)p.total() * 1000 / 8000;
    return (uint16_t)(ms > 65535 ? 65535 : ms);
}

}  // namespace SoundSynth
#endif  // SQW_AUDIO
