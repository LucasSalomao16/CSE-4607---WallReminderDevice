#include "text_ascii.h"
#include <cstdint>

// Latin-1 letters U+00C0..U+00FF -> base ASCII letter, one char each.
// Index = code point - 0xC0. (Æ -> A, ß -> s, × -> x, ÷ -> /, Þ -> P)
static const char LATIN1[] =
    "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPs"    // C0..DF
    "aaaaaaaceeeeiiiidnooooo/ouuuuypy";   // E0..FF
static_assert(sizeof(LATIN1) == 64 + 1, "one char per code point C0..FF");

// ASCII replacement for one code point (may be several chars, e.g. "...").
static const char* replacement(uint32_t cp) {
    switch (cp) {
        case 0x00A0:                                    return " ";   // no-break space
        case 0x00A1:                                    return "!";   // ¡
        case 0x00BF:                                    return "?";   // ¿
        case 0x00B4: case 0x2018: case 0x2019:
        case 0x201A: case 0x201B: case 0x2032:          return "'";   // ´ ‘ ’ ‚ ‛ ′
        case 0x00AB: case 0x00BB: case 0x201C:
        case 0x201D: case 0x201E: case 0x201F:
        case 0x2033:                                    return "\"";  // « » “ ” „ ‟ ″
        case 0x2010: case 0x2011: case 0x2012:
        case 0x2013: case 0x2014: case 0x2015:
        case 0x2212:                                    return "-";   // hyphens, – —, minus
        case 0x2026:                                    return "..."; // …
        case 0x2022: case 0x00B7:                       return "*";   // • ·
        case 0xFE0E: case 0xFE0F: case 0x200B:
        case 0x200C: case 0x200D: case 0xFEFF:          return "";    // invisible: emoji style, zero-width
    }
    return "?";
}

void toPanelAscii(const char* in, char* out, int outSize) {
    if (outSize <= 0) return;
    const unsigned char* p = (const unsigned char*)in;
    int n = 0;

    while (*p != '\0') {
        uint32_t cp;
        int len;                                  // bytes in this UTF-8 sequence
        unsigned char b = *p;
        if      (b < 0x80)           { cp = b;        len = 1; }
        else if ((b & 0xE0) == 0xC0) { cp = b & 0x1F; len = 2; }
        else if ((b & 0xF0) == 0xE0) { cp = b & 0x0F; len = 3; }
        else if ((b & 0xF8) == 0xF0) { cp = b & 0x07; len = 4; }   // emoji live here
        else                         { cp = '?';      len = 1; }   // stray continuation byte

        // Read the continuation bytes (10xxxxxx). A broken sequence -> '?'.
        for (int i = 1; i < len; i++) {
            if ((p[i] & 0xC0) != 0x80) { cp = '?'; len = i; break; }
            cp = (cp << 6) | (p[i] & 0x3F);
        }
        p += len;

        const char* rep;
        char one[2] = {0, 0};
        if (cp < 0x80) {
            one[0] = (cp < 32) ? ' ' : (char)cp;  // tabs/newlines -> space
            rep = one;
        } else if (cp >= 0xC0 && cp <= 0xFF) {
            one[0] = LATIN1[cp - 0xC0];
            rep = one;
        } else {
            rep = replacement(cp);
        }

        for (; *rep != '\0' && n < outSize - 1; rep++) out[n++] = *rep;
    }
    out[n] = '\0';
}
