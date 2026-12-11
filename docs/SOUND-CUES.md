# Detection sounds — cue table, boards, defaults

Short synthesised phrases for detections, rendered by one shared synth
(`src/sound_synth.cpp`) that runs both on the boards with a speaker and,
unchanged, in the host test `test/sound_cues_test.cpp` (which also writes
the WAVs people listen to). The cue recipes follow the verified legacy
PotsWatch (`42712a08f4b8b7d8c7ba667415bc1a69deafdf20`,
`src/sound_synth.cpp` / `src/sound.cpp` there): character and working
recipes are borrowed by meaning, not copied samples, and no known melody
is reproduced.

## Boards with the speaker on

`SQW_SPEAKER` (and therefore `SQW_AUDIO`, the synth) is enabled **per
board that has a confirmed speaker plus a backend** — never by SoC alone:

Freenove S3 / S3-35, T-Deck Plus, WIO Tracker L2 Pro, MeowKit, StickS3,
Cardputer ADV, Waveshare C5 3.5", and now the two 1.54" boards
`XIAOZHI_CUBE` / `XIAOZHI_ZHENGCHEN`. The classic CYD (ESP32) build and
its menu are untouched: it has no speaker path and no `SoundSynth`
symbols in the ELF (verified).

On the 1.54" boards the amp is a bare I2S amplifier wired straight to
the SoC: speaker **DOUT 7 / BCLK 15 / LRCK 16**, no ES8311, no
amp-enable pin; it sleeps when the I2S clocks stop (same pattern as the
T-Deck Plus's MAX98357A). Playback is **TX only**: `Sound::begin()`
installs a master-TX I2S driver at the shared 16 kHz rate and never
opens a microphone/recording path. The GPIO/DAC wiring is unchanged.

One playback path serves every speaker board: `SoundSynth::Player`
renders a cue a chunk at a time (no whole-cue PSRAM buffer, the Cardputer
ADV keeps working), through the same soft limiter the tests measure,
into the existing queue/task in `src/sound.cpp`. The stock gates are
reused as-is: sound mode, volume, hush (silence mode), night, dedup and
the watch-list priority in `main.cpp` — no gate was added or removed,
and classification is unchanged.

## Defaults and saved settings

- **Clean install on `xiaozhi-cube-154` / `zhengchen-154`:** detection
  sounds are **ALERTS-on by default** (`DEFAULT_SOUND_MODE = 1` in
  `src/settings.cpp`, volume default 25% as for the other bare-amp
  boards).
- **Saved settings win.** `sndMode` is read back as saved, including an
  explicit OFF: an owner who turned sound off keeps it off after the
  upgrade. Only the *default for a board with no saved key* changed.
  (A saved value > 2 is still clamped to OFF, as before.)
- All other boards keep their existing default (OFF) and their existing
  opt-in peripheral modes.

## One phrase per detection type

`Sound::cueForDetection(DetectionType)` (`include/sound.h`) maps every
`DetectionType` in `include/state.h` to its own `DET_*` cue; `UNKNOWN`
and any out-of-range value fall back to the neutral `DET_UNKNOWN`.
The alert path in `main.cpp` plays `cueForDetection(d.type)` under the
existing interrupt rules. Aesthetic: short friendly robotic phrases,
smooth attack/release (COS envelopes), loudness aligned across cues,
no clipping (the host test asserts peak ≤ 0.95 and pairwise spectral
distance above threshold for every pair).

| DetectionType | Cue | Character |
|---|---|---|
| FLOCK | DET_FLOCK | shutter click, rising chirp, low square |
| AXON | DET_AXON | shutter, two low thuds, falling chirp |
| META | DET_META | glasses: muted jazz chord (3 sines) + soft top note |
| SKIMMER | DET_SKIMMER | card-drag air sweep, saw growl |
| RAVEN | DET_RAVEN | low thump, sensor ping rising |
| AIRTAG | DET_AIRTAG | Apple tag: soft low-index FM marimba bells |
| DRONE | DET_DRONE | rotor flutter winding up |
| ALPR | DET_ALPR | shutter, fast narrow sweep, got-one blip |
| CAMERA | DET_CAMERA | muted double shutter + film-advance drag + soft ping |
| SAMSUNG_TAG | DET_SAMSUNG_TAG | two pings, a higher third |
| GOOGLE_TAG | DET_GOOGLE_TAG | four quick climbing pings |
| TILE | DET_TILE | two pings, the third drops |
| RING | DET_RING | doorbell ding-dong (FM bells) |
| DEAUTH | DET_DEAUTH | three harsh saw growls, falling |
| EVILTWIN | DET_EVILTWIN | same tone, then out-of-tune sag |
| IBEACON | DET_IBEACON | two patient soft tones |
| HACKER | DET_HACKER | Flipper/hacker: dolphin glissando up, then down |
| LORAWAN | DET_LORAWAN | slow low chirp, one soft bell |
| MINE | DET_MINE | bright rise + happy blip (owner's own name) |
| LISTENER | DET_LISTENER | air sweep up-down, soft sine |
| UNKNOWN / out of range | DET_UNKNOWN | neutral fallback: two plain rising beeps |

**Re-check after the catalogue import (task `t_b46f3079`):** this table
is bound to the current `DetectionType` enum by name in
`cueForDetection()` and pinned by the host test, but if the import adds
or renames types, every new type must get its own phrase (the test
fails on a type without one) and the semantic mapping must be
re-verified — never by enum position.

## Verification (this task)

- `make -C test` — green, incl. `sound_cues_test`: coverage of every
  type + fallback, envelope (first/last samples near zero), no clipping,
  pairwise distinctness, WAVs in `test/out/cues/` incl.
  `demo_detection_cues.wav` (all detection phrases back to back, from
  the same synth).
- `pio run -e cyd -e zhengchen-154 -e xiaozhi-cube-154` and
  `-e freenove-s3` (existing S3 audio target, shared backend) — all
  SUCCESS; flash/RAM in the card handoff. ELF check: `SoundSynth`
  symbols present in cube/zhengchen/freenove-s3, absent in `cyd`.
- No hardware flash was performed (compile proof only); there was no
  agreed bench board for this card. Listening check = the demo WAV.
