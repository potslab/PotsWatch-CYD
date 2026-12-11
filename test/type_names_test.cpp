// type_names_test — RU display names for the CYD DetectionType catalogue.
// The tables came from the old PotsWatch tree, whose enum has types CYD
// does not (MESH/TACTICAL/...); this test pins the adapted tables to the
// enum that actually ships: every catalogue type has a non-empty RU name
// in all three forms, UNKNOWN falls back, and display() follows lang.
#include "type_names.h"
#include "settings.h"
#include <cstdio>
#include <cstring>

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static bool hasCyrillic(const char* s) {
    if (!s || !*s) return false;
    for (const unsigned char* p = (const unsigned char*)s; *p; p++)
        if (*p >= 0xD0 && *p <= 0xD3) return true;  // UTF-8 lead bytes for Cyrillic
    return false;
}

int main() {
    // Every catalogue type (1..COUNT-1, MINE included) names in RU.
    for (uint8_t v = 1; v < (uint8_t)DetectionType::COUNT; v++) {
        const DetectionType t = (DetectionType)v;
        CHECK(hasCyrillic(TypeNames::ru(t)), "ru(%s) missing/empty: '%s'", detectionTypeName(t), TypeNames::ru(t));
        CHECK(hasCyrillic(TypeNames::cellRu(t)), "cellRu(%s) missing/empty: '%s'", detectionTypeName(t), TypeNames::cellRu(t));
        CHECK(hasCyrillic(TypeNames::headlineRu(t)), "headlineRu(%s) missing/empty: '%s'", detectionTypeName(t), TypeNames::headlineRu(t));
    }
    // Fallback for UNKNOWN / out-of-range: never empty, never crashes.
    CHECK(TypeNames::ru(DetectionType::UNKNOWN)[0] != '\0', "ru(UNKNOWN) empty");
    CHECK(TypeNames::cellRu(DetectionType::UNKNOWN)[0] != '\0', "cellRu(UNKNOWN) empty");
    CHECK(TypeNames::headlineRu(DetectionType::UNKNOWN)[0] != '\0', "headlineRu(UNKNOWN) empty");
    CHECK(TypeNames::ru((DetectionType)250)[0] != '\0', "ru(250) empty");

    // display() is the EN code in EN and the RU name in RU.
    Settings::s_lang = 0;
    CHECK(strcmp(TypeNames::display(DetectionType::FLOCK), "FLOCK") == 0,
          "display EN FLOCK=' %s'", TypeNames::display(DetectionType::FLOCK));
    Settings::s_lang = 1;
    CHECK(hasCyrillic(TypeNames::display(DetectionType::FLOCK)),
          "display RU FLOCK='%s'", TypeNames::display(DetectionType::FLOCK));
    CHECK(strcmp(TypeNames::display(DetectionType::FLOCK), TypeNames::ru(DetectionType::FLOCK)) == 0,
          "display RU != ru()");
    Settings::s_lang = 0;

    if (fails) { printf("type_names_test: %d FAILURES\n", fails); return 1; }
    printf("type_names_test: OK\n");
    return 0;
}
