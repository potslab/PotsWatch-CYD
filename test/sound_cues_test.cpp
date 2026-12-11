// PotsWatch-CYD — the speaker's cue set, rendered on a desktop.
//
// Every sound in Sound::Id is synthesised here by the same code the firmware
// runs (src/sound_synth.cpp), at 16 kHz — the rate every speaker board in
// this tree plays at (the classic CYD's DAC path is switched off, see
// sound.h, so no cue needs to survive 8 kHz) — and written out as WAVs.
// That makes three things checkable that a comment cannot:
//
// 1. Each cue makes sound at all, and makes it for the length it claims.
// 2. No two cues are the same cue. "A unique sound for every detection
//    type" is a claim about a set, and the way it fails is two entries
//    written a month apart drifting into being identical. The test
//    compares rendered audio, not recipes, so two different recipes that
//    happen to sound alike also fail.
// 3. Nothing clips. The limiter is meant to be a safety net, not the mix.
//
// It also checks the DetectionType -> cue mapping: every real category in
// include/state.h has its own phrase, and anything unknown (UNKNOWN, or a
// value past the end of the enum) lands on the neutral fallback cue.
//
//   make sound_cues_test
//   ./out/sound_cues_test            # check, and write WAVs to out/cues/
//   ./out/sound_cues_test --wav DIR  # write them somewhere else
//
// The WAVs are 16-bit unsigned mono at 16 kHz, the I2S boards' own format,
// plus one concatenated demo of the detection cues only, for listening.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>

#include "sound.h"
#include "sound_synth.h"
#include "state.h"

static int g_fail = 0;
#define CHECK(cond, ...) do { if (!(cond)) { g_fail++; \
    std::printf("  FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

namespace {

constexpr uint32_t RATE = 16000;   // every speaker board's I2S rate

struct Rendered {
    std::vector<float> pcm;       // mono, -1..1
    int peakClip = 0;             // samples the limiter had to catch
    float peak = 0;
};

// Renders a cue the way src/sound.cpp does: a Player, a static echo line, one
// chunk at a time.
Rendered render(Sound::Id id) {
    static float echo[SoundSynth::MAX_ECHO_MS * 16000 / 1000];
    const int cap = (int)(SoundSynth::MAX_ECHO_MS * RATE / 1000);
    SoundSynth::Player p;
    Rendered r;
    if (!p.begin(id, RATE, 0.9f, echo, cap)) return r;
    for (int n; const float* chunk = p.next(&n); )
        for (int i = 0; i < n; i++) {
            if (std::fabs(chunk[i]) > 0.999f) r.peakClip++;
            if (std::fabs(chunk[i]) > r.peak) r.peak = std::fabs(chunk[i]);
            r.pcm.push_back(chunk[i]);
        }
    return r;
}

double rmsDb(const std::vector<float>& v) {
    if (v.empty()) return -200.0;
    double s = 0;
    for (float x : v) s += (double)x * x;
    return 10.0 * std::log10(s / (double)v.size() + 1e-12);
}

// A cheap fingerprint: the energy in eight bands, across the whole cue.
std::vector<double> fingerprint(const std::vector<float>& v) {
    static const int BANDS = 8;
    static const double EDGE[BANDS + 1] = { 0, 200, 400, 700, 1100, 1700, 2600, 3400, 5000 };
    std::vector<double> out(BANDS, 0.0);
    for (int b = 0; b < BANDS; b++) {
        double acc = 0;
        int bins = 0;
        for (double f = EDGE[b] + 25; f < EDGE[b + 1] && f < RATE * 0.45; f *= 1.12, bins++) {
            double re = 0, im = 0;
            const double w = 2.0 * M_PI * f / (double)RATE;
            const int stride = 3;
            for (size_t i = 0; i < v.size(); i += stride) {
                re += v[i] * std::cos(w * (double)i);
                im += v[i] * std::sin(w * (double)i);
            }
            acc += std::sqrt(re * re + im * im);
        }
        out[b] = acc / (bins ? bins : 1);
    }
    double norm = 0;
    for (double x : out) norm += x * x;
    norm = std::sqrt(norm);
    if (norm > 1e-9) for (double& x : out) x /= norm;
    return out;
}

double distance(const std::vector<double>& a, const std::vector<double>& b) {
    double s = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); i++) s += (a[i] - b[i]) * (a[i] - b[i]);
    return std::sqrt(s);
}

// 16-bit unsigned mono WAV at the I2S boards' own rate.
bool writeWav(const char* path, const std::vector<float>& pcm) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    const uint32_t n = (uint32_t)pcm.size();
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + n * 2); std::fwrite("WAVE", 1, 4, f);
    std::fwrite("fmt ", 1, 4, f); u32(16); u16(1); u16(1);
    u32(RATE); u32(RATE * 2); u16(2); u16(16);
    std::fwrite("data", 1, 4, f); u32(n * 2);
    for (float x : pcm) {
        const float c = x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
        const int16_t s = (int16_t)(c * 32767.0f);
        std::fwrite(&s, 2, 1, f);
    }
    std::fclose(f);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    const char* dir = "out/cues";
    for (int i = 1; i < argc; i++)
        if (!std::strcmp(argv[i], "--wav") && i + 1 < argc) dir = argv[++i];
    char cmd[512];
    std::snprintf(cmd, sizeof cmd, "mkdir -p %s", dir);
    if (std::system(cmd)) { std::printf("cannot make %s\n", dir); return 1; }

    static const struct { Sound::Id id; const char* name; bool detection; } NAMES[] = {
        { Sound::Id::NEW_DEVICE, "new_device", false }, { Sound::Id::WATCH_HIT, "watch_hit", false },
        { Sound::Id::LOW_BATTERY, "low_battery", false }, { Sound::Id::MESSAGE, "message", false },
        { Sound::Id::VISITOR, "visitor", false }, { Sound::Id::THROW, "throw", false },
        { Sound::Id::LAND, "land", false }, { Sound::Id::CLIPPY, "clippy", false },
        { Sound::Id::TOAST_POP, "toast_pop", false }, { Sound::Id::PLUG_IN, "plug_in", false },
        { Sound::Id::UNPLUG, "unplug", false }, { Sound::Id::LAND_TOASTER, "land_toaster", false },
        { Sound::Id::LAND_YETI, "land_yeti", false }, { Sound::Id::HEADS_UP, "heads_up", false },
        { Sound::Id::WD_FIX, "wd_fix", false }, { Sound::Id::WD_LOST, "wd_lost", false },
        { Sound::Id::WD_TICK, "wd_tick", false },
        { Sound::Id::DET_UNKNOWN, "det_unknown", true },
        { Sound::Id::DET_FLOCK, "det_flock", true }, { Sound::Id::DET_AXON, "det_axon", true },
        { Sound::Id::DET_META, "det_meta", true }, { Sound::Id::DET_SKIMMER, "det_skimmer", true },
        { Sound::Id::DET_RAVEN, "det_raven", true }, { Sound::Id::DET_AIRTAG, "det_airtag", true },
        { Sound::Id::DET_DRONE, "det_drone", true }, { Sound::Id::DET_ALPR, "det_alpr", true },
        { Sound::Id::DET_CAMERA, "det_camera", true },
        { Sound::Id::DET_SAMSUNG_TAG, "det_samsung_tag", true },
        { Sound::Id::DET_GOOGLE_TAG, "det_google_tag", true },
        { Sound::Id::DET_TILE, "det_tile", true }, { Sound::Id::DET_RING, "det_ring", true },
        { Sound::Id::DET_DEAUTH, "det_deauth", true },
        { Sound::Id::DET_EVILTWIN, "det_eviltwin", true },
        { Sound::Id::DET_IBEACON, "det_ibeacon", true },
        { Sound::Id::DET_HACKER, "det_hacker", true },
        { Sound::Id::DET_LORAWAN, "det_lorawan", true },
        { Sound::Id::DET_MINE, "det_mine", true },
        { Sound::Id::DET_LISTENER, "det_listener", true },
    };
    const int count = (int)(sizeof NAMES / sizeof NAMES[0]);

    // Every enum value has a name here, and every name a cue.
    CHECK(count == (int)Sound::Id::COUNT,
          "%d cues named but Sound::Id::COUNT is %d", count, (int)Sound::Id::COUNT);

    // The DetectionType -> cue map: one phrase per real category (state.h's
    // enum, walked by name so a new type fails here until it gets a cue),
    // and the neutral fallback for UNKNOWN and for values past the end.
    struct MapCase { DetectionType type; Sound::Id cue; const char* name; };
    static const MapCase MAP[] = {
        { DetectionType::FLOCK, Sound::Id::DET_FLOCK, "FLOCK" },
        { DetectionType::AXON, Sound::Id::DET_AXON, "AXON" },
        { DetectionType::META, Sound::Id::DET_META, "META" },
        { DetectionType::SKIMMER, Sound::Id::DET_SKIMMER, "SKIMMER" },
        { DetectionType::RAVEN, Sound::Id::DET_RAVEN, "RAVEN" },
        { DetectionType::AIRTAG, Sound::Id::DET_AIRTAG, "AIRTAG" },
        { DetectionType::DRONE, Sound::Id::DET_DRONE, "DRONE" },
        { DetectionType::ALPR, Sound::Id::DET_ALPR, "ALPR" },
        { DetectionType::CAMERA, Sound::Id::DET_CAMERA, "CAMERA" },
        { DetectionType::SAMSUNG_TAG, Sound::Id::DET_SAMSUNG_TAG, "SAMSUNG_TAG" },
        { DetectionType::GOOGLE_TAG, Sound::Id::DET_GOOGLE_TAG, "GOOGLE_TAG" },
        { DetectionType::TILE, Sound::Id::DET_TILE, "TILE" },
        { DetectionType::RING, Sound::Id::DET_RING, "RING" },
        { DetectionType::DEAUTH, Sound::Id::DET_DEAUTH, "DEAUTH" },
        { DetectionType::EVILTWIN, Sound::Id::DET_EVILTWIN, "EVILTWIN" },
        { DetectionType::IBEACON, Sound::Id::DET_IBEACON, "IBEACON" },
        { DetectionType::HACKER, Sound::Id::DET_HACKER, "HACKER" },
        { DetectionType::LORAWAN, Sound::Id::DET_LORAWAN, "LORAWAN" },
        { DetectionType::MINE, Sound::Id::DET_MINE, "MINE" },
        { DetectionType::LISTENER, Sound::Id::DET_LISTENER, "LISTENER" },
        { DetectionType::UNKNOWN, Sound::Id::DET_UNKNOWN, "UNKNOWN" },
    };
    for (const MapCase& c : MAP) {
        const Sound::Id got = Sound::cueForDetection(c.type);
        CHECK(got == c.cue, "%s maps to cue %d, want %d", c.name, (int)got, (int)c.cue);
    }
    CHECK(Sound::cueForDetection((DetectionType)250) == Sound::Id::DET_UNKNOWN,
          "an out-of-range type does not fall back to DET_UNKNOWN");
    // The enum must not have grown a real type this table does not know:
    // UNKNOWN(0) + every catalogue type + MINE + LISTENER = COUNT - 1 names
    // above (COUNT itself plus the fallback row makes the walk exact).
    CHECK((int)DetectionType::COUNT - 1 == (int)(sizeof MAP / sizeof MAP[0]) - 1,
          "DetectionType::COUNT is %d but the cue map names %d types: a new type needs its own cue",
          (int)DetectionType::COUNT, (int)(sizeof MAP / sizeof MAP[0]) - 1);

    std::printf("rendering %d cues at 16 kHz\n\n", count);
    std::printf("%-18s %6s %6s %6s %s\n", "cue", "ms", "rms", "peak", "wav");
    std::vector<std::vector<double>> prints;
    std::vector<std::string> names;
    std::vector<float> demo;          // the detection cues, back to back
    for (int i = 0; i < count; i++) {
        const Rendered r = render(NAMES[i].id);
        const int ms = (int)(r.pcm.size() * 1000 / RATE);
        char path[512];
        std::snprintf(path, sizeof path, "%s/%s.wav", dir, NAMES[i].name);
        const bool ok = writeWav(path, r.pcm);

        std::printf("%-18s %6d %5.1f %6.2f %s%s\n", NAMES[i].name, ms, rmsDb(r.pcm), r.peak,
                    ok ? "yes" : "NO", r.pcm.empty() ? "  <-- SILENT" : "");

        CHECK(!r.pcm.empty(), "%s renders nothing", NAMES[i].name);
        CHECK(ms >= 40, "%s is %d ms: too short to be a cue", NAMES[i].name, ms);
        CHECK(ms <= 4000, "%s is %d ms: longer than any cue should be", NAMES[i].name, ms);
        CHECK(rmsDb(r.pcm) > -40.0, "%s is too quiet to hear (%.1f dB)", NAMES[i].name, rmsDb(r.pcm));
        CHECK(r.peakClip == 0, "%s hits the limiter %d times", NAMES[i].name, r.peakClip);
        // The durations the firmware reports have to match what it renders.
        const int saidMs = SoundSynth::cueMs(NAMES[i].id);
        CHECK(std::abs(ms - saidMs) <= 2, "%s: cueMs says %d, renders %d", NAMES[i].name, saidMs, ms);

        if (NAMES[i].detection) {
            demo.insert(demo.end(), r.pcm.begin(), r.pcm.end());
            demo.insert(demo.end(), RATE / 4, 0.0f);   // 250 ms of quiet between phrases
        }
        prints.push_back(fingerprint(r.pcm));
        names.push_back(NAMES[i].name);
    }
    {
        char path[512];
        std::snprintf(path, sizeof path, "%s/demo_detection_cues.wav", dir);
        CHECK(writeWav(path, demo), "cannot write the demo WAV to %s", path);
    }

    // The uniqueness check over rendered audio, not recipes.
    std::printf("\npairwise spectral distance (closest eight pairs)\n");
    struct Pair { double d; int a, b; };
    std::vector<Pair> pairs;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            pairs.push_back({ distance(prints[i], prints[j]), i, j });
    std::sort(pairs.begin(), pairs.end(), [](const Pair& x, const Pair& y) { return x.d < y.d; });
    for (int k = 0; k < 8 && k < (int)pairs.size(); k++)
        std::printf("  %-18s %-18s %.4f\n", names[pairs[k].a].c_str(), names[pairs[k].b].c_str(), pairs[k].d);
    for (const Pair& p : pairs)
        CHECK(p.d > 0.02, "%s and %s are the same cue (%.4f)", names[p.a].c_str(), names[p.b].c_str(), p.d);

    std::printf("\n%s (%d failures), wav files in %s\n", g_fail ? "FAILED" : "OK", g_fail, dir);
    return g_fail ? 1 : 0;
}
