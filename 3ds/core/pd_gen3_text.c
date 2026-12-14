// GPL-3.0, see ../NOTICE. A Gen 3 string as UTF-8 (pd_rom_text.h's pd_rom_text_decode), alone in a file so a scan can
// link it without the rest of the core (the Android app's AUTO, pd_autoscan.c).
#include "pd_rom_text.h"

#include <stdbool.h>
#include <string.h>

// The Gen 3 charset (pret's charmap.txt), the European letters included; NULL = a byte a name doesn't hold.
static const char* gen3_char(uint8_t c, char one[2]) {
    one[1] = 0;
    if (c >= 0xBB && c <= 0xD4) { one[0] = (char) ('A' + c - 0xBB); return one; }
    if (c >= 0xD5 && c <= 0xEE) { one[0] = (char) ('a' + c - 0xD5); return one; }
    if (c >= 0xA1 && c <= 0xAA) { one[0] = (char) ('0' + c - 0xA1); return one; }
    switch (c) {
    case 0x00: return " ";
    case 0x01: return "À"; case 0x02: return "Á"; case 0x03: return "Â"; case 0x04: return "Ç"; case 0x05: return "È";
    case 0x06: return "É"; case 0x07: return "Ê"; case 0x08: return "Ë"; case 0x09: return "Ì"; case 0x0B: return "Î";
    case 0x0C: return "Ï"; case 0x0D: return "Ò"; case 0x0E: return "Ó"; case 0x0F: return "Ô"; case 0x10: return "Œ";
    case 0x11: return "Ù"; case 0x12: return "Ú"; case 0x13: return "Û"; case 0x14: return "Ñ"; case 0x15: return "ß";
    case 0x16: return "à"; case 0x17: return "á"; case 0x19: return "ç"; case 0x1A: return "è"; case 0x1B: return "é";
    case 0x1C: return "ê"; case 0x1D: return "ë"; case 0x1E: return "ì"; case 0x20: return "î"; case 0x21: return "ï";
    case 0x22: return "ò"; case 0x23: return "ó"; case 0x24: return "ô"; case 0x25: return "œ"; case 0x26: return "ù";
    case 0x27: return "ú"; case 0x28: return "û"; case 0x29: return "ñ"; case 0x2A: return "º"; case 0x2B: return "ª";
    case 0x2D: return "&"; case 0x2E: return "+"; case 0x35: return "="; case 0x36: return ";"; case 0x51: return "¿";
    case 0x52: return "¡"; case 0x5A: return "Í"; case 0x5B: return "%"; case 0x5C: return "("; case 0x5D: return ")";
    case 0x68: return "â"; case 0x6F: return "í"; case 0x85: return "<"; case 0x86: return ">";
    case 0xAB: return "!"; case 0xAC: return "?"; case 0xAD: return "."; case 0xAE: return "-"; case 0xB0: return "...";
    case 0xB1: case 0xB2: return "\""; case 0xB3: case 0xB4: return "'"; case 0xB5: return "♂"; case 0xB6: return "♀";
    case 0xB7: return "$"; case 0xB8: return ","; case 0xB9: return "×"; case 0xBA: return "/"; case 0xF0: return ":";
    case 0xF1: return "Ä"; case 0xF2: return "Ö"; case 0xF3: return "Ü"; case 0xF4: return "ä"; case 0xF5: return "ö";
    case 0xF6: return "ü";
    case 0xFE: case 0xFA: case 0xFB: return " ";
    default: return NULL;
    }
}

int pd_rom_text_decode(const uint8_t* src, size_t maxLen, char* out, size_t outLen) {
    size_t n = 0, end = 0;
    bool letter = false;
    out[0] = 0;
    while (end < maxLen && src[end] != 0xFF) end++;
    if (end == maxLen) return 0;
    for (size_t i = 0; i < end; i++) {
        char one[2];
        uint8_t c = src[i];
        if (c == 0xFC) { // a control code and its arguments (the app's FC_ARGS)
            static const uint8_t FC_ARGS[] = { 0, 1, 1, 1, 3, 1, 1, 0, 1, 0, 0, 2, 1, 1, 1, 0, 2, 1, 1, 1, 1, 0, 0, 0, 0 };
            uint8_t code = i + 1 < end ? src[i + 1] : 0;
            i += 1 + (code < sizeof FC_ARGS ? FC_ARGS[code] : 0);
            continue;
        }
        const char* s = gen3_char(c, one);
        if (!s) return 0;
        if ((c >= 0xBB && c <= 0xEE) || (c >= 0x01 && c <= 0x29) || (c >= 0xF1 && c <= 0xF6)) letter = true;
        size_t l = strlen(s);
        if (n + l + 1 > outLen) break;
        if (*s == ' ' && (!n || out[n - 1] == ' ')) continue;
        memcpy(out + n, s, l);
        n += l;
    }
    while (n && out[n - 1] == ' ') n--;
    out[n] = 0;
    return letter && n > 0;
}
