/* GPL-3.0, see ../NOTICE. RETAIL ENGINE (retail_engine.h): app/.../companion/data/RetailEngine.kt in C, over the same
 * fingerprints (retail_engine_gen.h, written with RetailEngineGen.kt by scripts/gen_retail_engine.py). */
#include "retail_engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bps.h"
#include "retail_engine_gen.h"

/* The window around a loading instruction (RetailEngineBuild.BEFORE / AFTER). */
enum { BEFORE = 12, AFTER = 14, MAX_VALUES = 64 };

typedef struct {
  uint32_t value;
  int n;
} Vote;

/* At least this share of an address's sites must hold (all of them when it has one or two). */
static int needed(int n) {
  if (n <= 2)
    return n;
  int k = (3 * n + 3) / 4;
  return k > 2 ? k : 2;
}

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* One "key=u:p:crc,u:p:crc,..." entry at *S (hex): its key, and the votes of its sites in ROM - the pool words at the
 * sites whose code window still matches retail's (the pool word blanked where it falls inside the window). *S moves
 * past the entry and its ';'. Returns the number of sites, -1 at the end. */
static int entry_votes(const char **s, const uint8_t *rom, size_t len, uint32_t *key, Vote *votes, int *nVotes) {
  const char *p = *s;
  if (!*p)
    return -1;
  char *end;
  *key = (uint32_t)strtoul(p, &end, 16);
  p = end + (*end == '=');
  int sites = 0;
  *nVotes = 0;
  while (*p && *p != ';') {
    uint32_t user = (uint32_t)strtoul(p, &end, 16);
    uint32_t pool = (uint32_t)strtoul(end + 1, &end, 16);
    uint32_t crc = (uint32_t)strtoul(end + 1, &end, 16);
    p = end + (*end == ',');
    sites++;
    if (user < BEFORE || (size_t)user - BEFORE + BEFORE + AFTER > len || (size_t)pool + 4 > len)
      continue;
    uint8_t w[BEFORE + AFTER];
    memcpy(w, rom + user - BEFORE, sizeof w);
    for (int k = 0; k < 4; k++) {
      long i = (long)pool + k - ((long)user - BEFORE);
      if (i >= 0 && i < (long)sizeof w)
        w[i] = 0;
    }
    if (bps_crc32(0, w, sizeof w) != crc)
      continue;
    uint32_t v = le32(rom + pool);
    int j = 0;
    while (j < *nVotes && votes[j].value != v)
      j++;
    if (j == *nVotes) {
      if (*nVotes == MAX_VALUES)
        continue;
      votes[(*nVotes)++] = (Vote){v, 0};
    }
    votes[j].n++;
  }
  *s = p + (*p == ';');
  return sites;
}

/* The value with the most votes (the first one of them on a tie, as Kotlin's maxByOrNull), NULL when none. */
static const Vote *top(const Vote *votes, int n, int *total) {
  const Vote *best = NULL;
  *total = 0;
  for (int i = 0; i < n; i++) {
    *total += votes[i].n;
    if (!best || votes[i].n > best->n)
      best = &votes[i];
  }
  return best;
}

/* One more failure in OUT->why, while there's room ("; " between them). */
static void note(RetailEngineProof *out, const char *what, uint32_t a, int got, int of) {
  size_t at = strlen(out->why);
  if (at + 48 < sizeof out->why)
    snprintf(out->why + at, sizeof out->why - at, "%s%s %X: %d of %d", at ? "; " : "", what, (unsigned)a, got, of);
}

int retail_engine_check(const uint8_t *rom, size_t len, RetailEngineProof *out) {
  memset(out, 0, sizeof *out);
  if (!rom || len < 0xC0)
    return 0;
  const struct RetailEngineGen *b = NULL;
  for (size_t i = 0; i < sizeof RETAIL_ENGINE_GEN / sizeof RETAIL_ENGINE_GEN[0]; i++)
    if (!memcmp(rom + 0xAC, RETAIL_ENGINE_GEN[i].code, 4) && rom[0xBC] == RETAIL_ENGINE_GEN[i].rev)
      b = &RETAIL_ENGINE_GEN[i];
  if (!b)
    return 0;
  out->id = b->id;
  out->retailCrc = b->retailCrc;
  const char *r = b->row;
  for (int i = 0; i < RETAIL_ENGINE_SLOTS && *r; i++) {
    char *end;
    out->row[i] = (int32_t)strtoul(r, &end, 16);
    r = end + (*end == ',');
  }
  Vote votes[MAX_VALUES];
  int nVotes, sites, total;
  uint32_t key;
  int ramOk = 1;
  for (const char *s = b->ram; (sites = entry_votes(&s, rom, len, &key, votes, &nVotes)) >= 0;) {
    const Vote *t = top(votes, nVotes, &total);
    if (!t || t->n < needed(sites) || t->value != key) {
      ramOk = 0;
      int mine = 0;
      for (int i = 0; i < nVotes; i++)
        if (votes[i].value == key)
          mine = votes[i].n;
      note(out, "RAM", key, mine, sites);
    }
  }
  if (!ramOk)
    return 1;
  out->ramProven = 1;
  int rowOk = 1;
  for (const char *s = b->rom; (sites = entry_votes(&s, rom, len, &key, votes, &nVotes)) >= 0;) {
    if (key >= RETAIL_ENGINE_SLOTS)
      continue;
    const Vote *t = top(votes, nVotes, &total);
    int proven = t && t->n >= needed(sites) && t->n * 10 >= total * 9 && t->value >= 0x08000000u && t->value < 0x0A000000u;
    int optional = 0;
    for (const char *o = b->optional; *o;) {
      char *end;
      if (strtoul(o, &end, 10) == key)
        optional = 1;
      o = end + (*end == ',');
    }
    if (proven)
      out->row[key] = (int32_t)t->value;
    else if (optional)
      out->row[key] = 0;
    else {
      rowOk = 0;
      note(out, "ROM slot", key, t ? t->n : 0, sites);
    }
  }
  out->rowOk = rowOk;
  return 1;
}
