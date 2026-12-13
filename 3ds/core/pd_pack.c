// DATA PACKS' reader (pd_pack.h). The format: datapacks/README.md.
#include "pd_pack.h"

#include "pd_ed25519.h"
#include "pd_game.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const struct pd_pack* pd_pack_active;
const char* pd_pack_app_version;

int pd_pack_version_cmp(const char* a, const char* b) {
    bool na = a && *a && isdigit((unsigned char)*a), nb = b && *b && isdigit((unsigned char)*b);
    if (!na || !nb) return na == nb ? 0 : na ? -1 : 1; // "dev" or "" is newest
    while (*a || *b) {
        long x = strtol(a, (char**)&a, 10), y = strtol(b, (char**)&b, 10);
        if (x != y) return x < y ? -1 : 1;
        if (*a == '.') a++;
        else if (*a) a += strlen(a); // a suffix ("-rc1") ends the comparison
        if (*b == '.') b++;
        else if (*b) b += strlen(b);
    }
    return 0;
}

// Copies s into dst (size n), cut to fit.
static void put(char* dst, size_t n, const char* s) {
    size_t len = strlen(s);
    if (len >= n) len = n - 1;
    memcpy(dst, s, len);
    dst[len] = 0;
}

static bool is_sha1(const char* s) {
    if (strlen(s) != 40) return false;
    for (int i = 0; i < 40; i++)
        if (!isdigit((unsigned char)s[i]) && !(s[i] >= 'a' && s[i] <= 'f')) return false;
    return true;
}

static bool is_version(const char* s) {
    if (!*s || strlen(s) >= 16) return false;
    for (; *s; s++)
        if (!isdigit((unsigned char)*s) && *s != '.') return false;
    return true;
}

static bool is_name(const char* s, size_t max) {
    if (!*s || strlen(s) >= max) return false;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_') return false;
    return true;
}

static bool parse_int(const char* s, int64_t* out) {
    if (!*s) return false;
    char* end;
    bool neg = *s == '-';
    unsigned long long v = strtoull(neg ? s + 1 : s, &end, 0);
    if (*end || end == (neg ? s + 1 : s)) return false;
    *out = neg ? -(int64_t)v : (int64_t)v;
    return true;
}

// The entry being read: kept only if it ends complete and with nothing it couldn't read.
static void finish(struct pd_pack* p, struct pd_pack_rom* r, bool* open, bool* bad) {
    if (!*open) return;
    *open = false;
    if (*bad || !r->engine || !r->config[0] || !r->title[0]) {
        p->skipped++;
        return;
    }
    for (int i = 0; i < p->romCount; i++)
        if (!strcmp(p->roms[i].sha1, r->sha1)) { // the first entry for a ROM wins
            p->skipped++;
            return;
        }
    if (p->romCount >= PD_PACK_ROMS_MAX) {
        p->skipped++;
        return;
    }
    p->roms[p->romCount++] = *r;
}

// The info entry being read: kept only if it ends with its id, title, a name, region and synopsis and nothing bad.
static void finish_info(struct pd_pack* p, struct pd_pack_info* in, bool* open, bool* bad) {
    if (!*open) return;
    *open = false;
    if (*bad || !in->title[0] || !in->nameCount || !in->region[0] || !in->synopsis[0]) {
        p->skipped++;
        return;
    }
    for (int i = 0; i < p->infoCount; i++)
        if (!strcmp(p->infos[i].id, in->id)) { // the first entry for an id wins
            p->skipped++;
            return;
        }
    if (p->infoCount >= PD_PACK_INFOS_MAX) {
        p->skipped++;
        return;
    }
    p->infos[p->infoCount++] = *in;
}

static bool is_plain(const char* s, size_t max) {
    if (!*s || strlen(s) >= max) return false;
    for (; *s; s++)
        if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9'))) return false;
    return true;
}

// One info key: false when the line is bad (the whole entry is then left out).
static bool info_key(struct pd_pack_info* in, const char* key, char* val) {
    struct {
        const char* key;
        char* dst;
        size_t size;
    } text[] = {
        {"title", in->title, sizeof in->title},          {"kind", in->kind, sizeof in->kind},
        {"system", in->system, sizeof in->system},       {"base", in->base, sizeof in->base},
        {"region", in->region, sizeof in->region},       {"author", in->author, sizeof in->author},
        {"version", in->version, sizeof in->version},    {"status", in->status, sizeof in->status},
        {"difficulty", in->difficulty, sizeof in->difficulty}, {"creatures", in->creatures, sizeof in->creatures},
        {"starters", in->starters, sizeof in->starters}, {"synopsis", in->synopsis, sizeof in->synopsis},
    };
    for (size_t i = 0; i < sizeof text / sizeof text[0]; i++)
        if (!strcmp(key, text[i].key)) {
            if (strlen(val) >= text[i].size) return false;
            put(text[i].dst, text[i].size, val);
            return true;
        }
    if (!strcmp(key, "names")) { // "names radicalred rr": plain names, space separated
        for (char* t = strtok(val, " \t"); t; t = strtok(NULL, " \t")) {
            if (in->nameCount >= PD_PACK_INFO_NAMES || !is_plain(t, sizeof in->names[0])) return false;
            put(in->names[in->nameCount++], sizeof in->names[0], t);
        }
        return true;
    }
    if (!strcmp(key, "tags")) { // "tags New region, QoL": comma separated
        for (char* t = strtok(val, ","); t; t = strtok(NULL, ",")) {
            while (*t == ' ') t++;
            size_t n = strlen(t);
            while (n && t[n - 1] == ' ') t[--n] = 0;
            if (!n) continue;
            if (in->tagCount >= PD_PACK_INFO_TAGS || n >= sizeof in->tags[0]) return false;
            put(in->tags[in->tagCount++], sizeof in->tags[0], t);
        }
        return true;
    }
    // No "needs" here: an older app reads info lines as the pack's own, and a "needs" there would hide the whole pack.
    return true; // a later format's key: skipped
}

bool pd_pack_parse(const char* text, size_t len, struct pd_pack* out) {
    static unsigned lastId;
    memset(out, 0, sizeof *out);
    out->id = ++lastId;
    if (!text || len > PD_PACK_FILE_MAX) return false;
    out->roms = calloc(PD_PACK_ROMS_MAX, sizeof *out->roms);
    out->infos = calloc(PD_PACK_INFOS_MAX, sizeof *out->infos);
    struct pd_pack_rom* cur = malloc(sizeof *cur);
    struct pd_pack_info* info = malloc(sizeof *info);
    if (!out->roms || !out->infos || !cur || !info) {
        free(cur);
        free(info);
        pd_pack_free(out);
        return false;
    }
    bool open = false, bad = false, header = false, infoOpen = false, infoBad = false;
    size_t pos = 0;
    while (pos < len) {
        size_t end = pos;
        while (end < len && text[end] != '\n') end++;
        char line[512];
        size_t n = end - pos;
        bool tooLong = n >= sizeof line;
        if (tooLong) n = sizeof line - 1;
        memcpy(line, text + pos, n);
        line[n] = 0;
        pos = end + 1;
        while (n && (line[n - 1] == '\r' || line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = 0;
        char* s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (!*s || *s == '#') continue;
        char* val = s;
        while (*val && *val != ' ' && *val != '\t') val++;
        if (*val) *val++ = 0;
        while (*val == ' ' || *val == '\t') val++;
        if (!header) { // the first line: "ropeaway-datapack <format>"
            if (strcmp(s, "ropeaway-datapack")) break;
            out->format = atoi(val);
            header = true;
            if (out->format != PD_PACK_FORMAT) break;
            continue;
        }
        if (tooLong) {
            bad = open;
            infoBad = infoOpen;
            continue;
        }
        // An info entry (format 1 apps before 0.4.12 skip its lines, as long as it comes before the first rom).
        if (!strcmp(s, "info")) {
            finish(out, cur, &open, &bad);
            finish_info(out, info, &infoOpen, &infoBad);
            memset(info, 0, sizeof *info);
            infoOpen = true;
            infoBad = !is_name(val, sizeof info->id);
            put(info->id, sizeof info->id, val);
            continue;
        }
        if (infoOpen && strcmp(s, "rom")) {
            if (!info_key(info, s, val)) infoBad = true;
            continue;
        }
        if (!strcmp(s, "rom")) {
            finish_info(out, info, &infoOpen, &infoBad);
            finish(out, cur, &open, &bad);
            memset(cur, 0, sizeof *cur);
            open = true;
            bad = !is_sha1(val);
            put(cur->sha1, sizeof cur->sha1, val);
        } else if (!open) {
            if (!strcmp(s, "serial")) {
                int64_t v;
                if (!parse_int(val, &v) || v <= 0) {
                    out->format = 0;
                    break;
                }
                out->serial = v;
            } else if (!strcmp(s, "needs")) {
                if (!is_version(val)) {
                    out->format = 0;
                    break;
                }
                put(out->needs, sizeof out->needs, val);
            } // other keys: a later format's, skipped
        } else if (!strcmp(s, "title")) {
            if (!*val || strlen(val) >= sizeof cur->title) bad = true;
            else put(cur->title, sizeof cur->title, val);
        } else if (!strcmp(s, "engine")) {
            cur->engine = !strcmp(val, "firered") ? PD_GAME_FIRERED : !strcmp(val, "emerald") ? PD_GAME_EMERALD : 0;
            if (!cur->engine) bad = true;
        } else if (!strcmp(s, "config")) {
            if (!is_name(val, sizeof cur->config)) bad = true;
            else put(cur->config, sizeof cur->config, val);
        } else if (!strcmp(s, "set")) {
            char* v = val;
            while (*v && *v != ' ' && *v != '\t') v++;
            if (*v) *v++ = 0;
            while (*v == ' ' || *v == '\t') v++;
            int64_t num;
            if (cur->setCount >= PD_PACK_SETS_MAX || !is_name(val, sizeof cur->sets[0].field) || !parse_int(v, &num)) {
                bad = true;
            } else {
                put(cur->sets[cur->setCount].field, sizeof cur->sets[0].field, val);
                cur->sets[cur->setCount++].value = num;
            }
        } else if (!strcmp(s, "needs")) {
            if (!is_version(val)) bad = true;
            else put(cur->needs, sizeof cur->needs, val);
        } else if (!strcmp(s, "verified")) {
            cur->verified = !strcmp(val, "yes");
        } // other keys (android-kind, later ones): skipped
    }
    finish(out, cur, &open, &bad);
    finish_info(out, info, &infoOpen, &infoBad);
    free(cur);
    free(info);
    if (!header || out->format != PD_PACK_FORMAT || out->serial <= 0) {
        pd_pack_free(out);
        return false;
    }
    return true;
}

void pd_pack_free(struct pd_pack* p) {
    if (!p) return;
    free(p->roms);
    p->roms = NULL;
    p->romCount = 0;
    free(p->infos);
    p->infos = NULL;
    p->infoCount = 0;
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool pd_pack_signed(const char* text, size_t len, const char* sigHex, size_t sigLen, const uint8_t pk[32]) {
    if (!text || !sigHex || !pk) return false;
    while (sigLen && isspace((unsigned char)*sigHex)) sigHex++, sigLen--;
    while (sigLen && isspace((unsigned char)sigHex[sigLen - 1])) sigLen--;
    if (sigLen != 128) return false;
    uint8_t sig[64];
    for (int i = 0; i < 64; i++) {
        int hi = hexval(sigHex[2 * i]), lo = hexval(sigHex[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        sig[i] = (uint8_t)(hi << 4 | lo);
    }
    return pd_ed25519_verify(sig, (const uint8_t*)text, len, pk);
}

const struct pd_pack_rom* pd_pack_find(const struct pd_pack* p, const char* sha1, const char* appVersion) {
    if (!p || !sha1) return NULL;
    if (p->needs[0] && pd_pack_version_cmp(appVersion, p->needs) < 0) return NULL;
    for (int i = 0; i < p->romCount; i++) {
        const struct pd_pack_rom* r = &p->roms[i];
        if (strcmp(r->sha1, sha1)) continue;
        if (r->needs[0] && pd_pack_version_cmp(appVersion, r->needs) < 0) return NULL;
        return r;
    }
    return NULL;
}

const struct pd_pack_info* pd_pack_find_info(const struct pd_pack* p, const char* plainName, const char* appVersion) {
    if (!p || !plainName || !*plainName) return NULL;
    if (p->needs[0] && pd_pack_version_cmp(appVersion, p->needs) < 0) return NULL;
    for (int i = 0; i < p->infoCount; i++) {
        const struct pd_pack_info* in = &p->infos[i];
        for (int k = 0; k < in->nameCount; k++)
            if (!strcmp(in->names[k], plainName)) return in;
    }
    return NULL;
}
