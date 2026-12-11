// SquachWatch-CYD — the speaker, on the boards that have one.
//
// The two Freenove S3 boards carry an ES8311 codec on the touch controller's
// I2C bus and a small mono amplifier behind it, with a speaker plug on the
// edge. Nothing else in the fleet has a speaker; this header is a set of
// no-ops everywhere else, so the pets and the mascot can ask for a sound
// without knowing whether anything is listening.
//
// Every sound is made on the fly from a short recipe (tones, a little voice,
// FM bells, filtered air, an echo), picked in the two Sound Labs of
// 2026-10-11 and 2026-10-14: no recordings in flash. The
// SOUND row in Settings is OFF (the default), ALERTS or ALL; VOLUME is LOW,
// MED or HIGH. The rules for when a sound may play are the CrowPanel
// buzzer's, applied to all of them: never with the screen dimmed, never at
// night (except a watch-list hit, which is what a watch list is for), never
// at boot, never through the security wipe. The alert sounds also follow the
// alert gate in main.cpp (alertMayInterrupt): a device the log never held.
#pragma once
#include <stdint.h>
#include "state.h"   // DetectionType, for cueForDetection() below

// SQUACHSIM: the browser emulator's builds have no speaker to drive.
// XIAOZHI_CUBE / XIAOZHI_ZHENGCHEN: the 1.54" boards with a bare I2S amp
// (simplex speaker DOUT 7 / BCLK 15 / LRCK 16, no ES8311 — see sound.cpp).
// Named per board, never by SoC: an ESP32-S3 alone proves nothing about a
// speaker being wired up.
#if (defined(FREENOVE_S3) || defined(FREENOVE_S3_35) || defined(TDECK_PLUS) || defined(WIO_TRACKER_L2_PRO) || defined(MEOWKIT) || defined(STICKS3) || defined(CARDPUTER_ADV) || defined(WS_C5_35) || defined(XIAOZHI_CUBE) || defined(XIAOZHI_ZHENGCHEN)) && !defined(SQUACHSIM)
#define SQW_SPEAKER 1
#else
#define SQW_SPEAKER 0
#endif

// The synth (src/sound_synth.cpp) only exists where a speaker does; the
// host cue test forces a speaker board flag to switch it on there too.
#if SQW_SPEAKER
#define SQW_AUDIO 1
#else
#define SQW_AUDIO 0
#endif

// The Freenove boards' power switch, which grew up around their speaker:
// BOOT held three seconds is POWER OFF (deep sleep, BOOT wakes it), the one
// restart its wake needs, and the power diary (POWERLOG) that follows a board
// through it. A separate list from the speaker's, because a board can have a
// speaker and no BOOT button to hold (the Core2), or a BOOT pin that is
// something else (the Waveshare C5s). Add a board here only once POWER OFF
// and its wake have been proven on it.
// Not in the emulator (SQUACHSIM): a browser tab has no power to switch off.
#if (defined(FREENOVE_S3) || defined(FREENOVE_S3_35) || defined(TDECK_PLUS) || defined(WIO_TRACKER_L2_PRO)) && !defined(SQUACHSIM)
#define SQW_BOOT_POWEROFF 1
#else
#define SQW_BOOT_POWEROFF 0
#endif

namespace Sound {
    enum class Id : uint8_t {
        NEW_DEVICE = 0,   // ALERTS: three climbing blips
        WATCH_HIT,        // ALERTS: the Bigfoot whoop, twice, with an echo
        LOW_BATTERY,      // ALERTS: a toy winding down, once per dip under 10%
        MESSAGE,          // ALL: two glass chimes, a squad message
        VISITOR,          // ALL: knock knock, a visitor walks in
        THROW,            // ALL: wheee, Squachy or a pet in the air
        LAND,             // ALL: splat, the first bounce off the floor
        CLIPPY,           // ALL: a doorstop spring, when C1iPPY speaks
        TOAST_POP,        // ALL: ptoing, a slice pops
        PLUG_IN,          // ALL: a warm swoop up, the lamp sees the cable
        UNPLUG,           // ALL: a warm fall, the cable comes out
        LAND_TOASTER,     // ALL: T0@$TY's landing, a tin clank and a rattle
        LAND_YETI,        // ALL: the yeti's landing, a grumpy "OOF"
        HEADS_UP,         // ALERTS: one Bigfoot whoop, a squadmate's serious catch
        WD_FIX,           // WARDRIVE SOUND: two rising beeps, the GPS has a fix
        WD_LOST,          // WARDRIVE SOUND: a falling slide, the fix is gone
        WD_TICK,          // WARDRIVE SOUND: a soft tick, new rows written
        // ---- one phrase per DetectionType (state.h), see cueForDetection()
        // and docs/SOUND-CUES.md. DET_UNKNOWN is the neutral fallback for
        // UNKNOWN and for any value past the end of the enum.
        DET_UNKNOWN,      // ALERTS: neutral two-beep fallback
        DET_FLOCK,        // ALERTS: shutter, rising chirp, low square
        DET_AXON,         // ALERTS: shutter, two low thuds, falling chirp
        DET_META,         // ALERTS: glasses — short muted jazz chord
        DET_SKIMMER,      // ALERTS: card-drag air sweep, saw growl
        DET_RAVEN,        // ALERTS: low thump, sensor ping up
        DET_AIRTAG,       // ALERTS: Apple tag — soft marimba bells
        DET_DRONE,        // ALERTS: rotor flutter winding up
        DET_ALPR,         // ALERTS: shutter, fast sweep, got-one blip
        DET_CAMERA,       // ALERTS: muted double shutter, soft ping
        DET_SAMSUNG_TAG,  // ALERTS: two pings and a higher third
        DET_GOOGLE_TAG,   // ALERTS: four quick climbing pings
        DET_TILE,         // ALERTS: two pings, the third drops
        DET_RING,         // ALERTS: doorbell ding-dong
        DET_DEAUTH,       // ALERTS: three harsh saw growls, falling
        DET_EVILTWIN,     // ALERTS: same tone, then out-of-tune sag
        DET_IBEACON,      // ALERTS: two patient soft tones
        DET_HACKER,       // ALERTS: dolphin glissando, up then down
        DET_LORAWAN,      // ALERTS: slow low chirp, one bell
        DET_MINE,         // ALERTS: caller's own pattern — bright rise
        DET_LISTENER,     // ALERTS: air sweep up-down, soft sine
        COUNT
    };

    // The detection phrase for a type: one unique cue per real
    // DetectionType, DET_UNKNOWN for UNKNOWN / out-of-range values.
    // Pure mapping (no hardware), so the host test can pin it down.
    inline Id cueForDetection(DetectionType t) {
        switch (t) {
            case DetectionType::FLOCK:       return Id::DET_FLOCK;
            case DetectionType::AXON:        return Id::DET_AXON;
            case DetectionType::META:        return Id::DET_META;
            case DetectionType::SKIMMER:     return Id::DET_SKIMMER;
            case DetectionType::RAVEN:       return Id::DET_RAVEN;
            case DetectionType::AIRTAG:      return Id::DET_AIRTAG;
            case DetectionType::DRONE:       return Id::DET_DRONE;
            case DetectionType::ALPR:        return Id::DET_ALPR;
            case DetectionType::CAMERA:      return Id::DET_CAMERA;
            case DetectionType::SAMSUNG_TAG: return Id::DET_SAMSUNG_TAG;
            case DetectionType::GOOGLE_TAG:  return Id::DET_GOOGLE_TAG;
            case DetectionType::TILE:        return Id::DET_TILE;
            case DetectionType::RING:        return Id::DET_RING;
            case DetectionType::DEAUTH:      return Id::DET_DEAUTH;
            case DetectionType::EVILTWIN:    return Id::DET_EVILTWIN;
            case DetectionType::IBEACON:     return Id::DET_IBEACON;
            case DetectionType::HACKER:      return Id::DET_HACKER;
            case DetectionType::LORAWAN:     return Id::DET_LORAWAN;
            case DetectionType::MINE:        return Id::DET_MINE;
            case DetectionType::LISTENER:    return Id::DET_LISTENER;
            default:                         return Id::DET_UNKNOWN;
        }
    }

#if SQW_SPEAKER
    // Once in setup(), after the touch controller has started the I2C bus.
    // Finds the codec, sets it up for 16 kHz playback and parks the amplifier
    // off. Boots silent: nothing plays until something asks.
    void begin();
    // Ask for a sound. Returns at once; a small task renders and plays it.
    // Honours the SOUND setting, night and the hush below unless `sample` is
    // set, which is how the Settings rows let the owner hear each level.
    void play(Id id, bool sample = false);
    // The screen is dimmed by the saver: whoever let it dim wanted the board
    // quiet. Nothing plays while this is set.
    void hush(bool on);
    // The security wipe: the amplifier off and the queue dropped, now.
    void quiet();
    // Whether the codec answered at begin(); the SYSTEM page reads it.
    bool present();
    // The bench: flip the amplifier enable's polarity if the schematic lied.
    void ampLow(bool activeLow);
#else
    inline void begin() {}
    inline void play(Id, bool = false) {}
    inline void hush(bool) {}
    inline void quiet() {}
    inline bool present() { return false; }
    inline void ampLow(bool) {}
#endif
}
