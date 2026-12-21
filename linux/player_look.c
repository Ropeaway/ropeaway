/* GPL-3.0. PLAYER LOOK: the Android app's PlayerLook.kt and LookArt in C (heroes only). See player_look.h. */
#include "player_look.h"

#include "pd_romart.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "player_look_sigs.h"

#define SIG_COUNT ((int)(sizeof PLAYER_LOOK_SIGS / sizeof PLAYER_LOOK_SIGS[0]))

static const struct hero {
  int engine;
  bool female;
  int frontTag, backTag;
  const char *key, *label, *game;
} HEROES[LOOK_HEROES] = {
    {ENGINE_FIRERED, false, 0x87, 0, "RED", "RED", "FIRERED"},
    {ENGINE_FIRERED, true, 0x88, 1, "LEAF", "LEAF", "LEAFGREEN"},
    {ENGINE_EMERALD, false, 0x47, 0, "BRENDAN", "BRENDAN", "EMERALD"},
    {ENGINE_EMERALD, true, 0x48, 1, "MAY", "MAY", "EMERALD"},
    {ENGINE_RUBY, false, 0, 0, "RS_BRENDAN", "BRENDAN", "RUBY"},
    {ENGINE_RUBY, true, 1, 1, "RS_MAY", "MAY", "SAPPHIRE"},
    {ENGINE_HEART_AND_SOUL, false, 0, 0, "GOLD", "GOLD", "HNS"},
    {ENGINE_HEART_AND_SOUL, true, 0, 0, "KRIS", "KRIS", "HNS"},
};

/* Frame size in tiles (w x h) of each sheet; 0 for palettes and pictures. */
static const unsigned char PART_W[LOOK_PARTS] = {2, 2, 4, 2, 4, 4, 2, 2, 4, 4, 4, 4, 4, 4, 4, 2, 2, 0, 0, 0, 8, 0, 0, 0, 0, 0};
static const unsigned char PART_H[LOOK_PARTS] = {4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0, 8, 0, 0, 0, 0, 0};
static const char *const PART_FILES[LOOK_PARTS] = {
    "fr_normal",   "fr_surf_run",    "fr_bike",       "fr_item",      "fr_fish",       "fr_vs_seeker_bike",
    "em_walking",  "em_running",     "em_mach_bike",  "em_acro_bike", "em_surfing",    "em_field_move",
    "em_fishing",  "em_underwater",  "em_watering",   "em_decorating", "rs_normal",    "ow_pal",
    "ow_reflection_pal", "underwater_pal", "back",   "back_pal",     "front",         "front_pal",
    "map_head",    "map_head_pal"};

static int frame_bytes(int part) { return PART_W[part] * PART_H[part] * 32; }

/* The fingerprint row of HERO's PART, or NULL. */
static const struct pd_blob_sig *sig_of(int hero, int part) {
  static signed short index[LOOK_HEROES][LOOK_PARTS];
  static bool made;
  if (!made) {
    for (int h = 0; h < LOOK_HEROES; h++)
      for (int p = 0; p < LOOK_PARTS; p++)
        index[h][p] = -1;
    for (int i = 0; i < SIG_COUNT; i++)
      index[PLAYER_LOOK_SIGS[i].hero][PLAYER_LOOK_SIGS[i].part] = (signed short)i;
    made = true;
  }
  if (hero < 0 || hero >= LOOK_HEROES || part < 0 || part >= LOOK_PARTS || index[hero][part] < 0)
    return NULL;
  return &PLAYER_LOOK_SIGS[index[hero][part]].sig;
}
static uint32_t part_size(int hero, int part) {
  const struct pd_blob_sig *s = sig_of(hero, part);
  return s ? s->size : 0;
}

int player_look_engine(const char *code) {
  if (!code)
    return -1;
  if (!strncmp(code, "BPR", 3) || !strncmp(code, "BPG", 3))
    return ENGINE_FIRERED;
  if (!strncmp(code, "BPE", 3))
    return ENGINE_EMERALD;
  if (!strncmp(code, "AXV", 3) || !strncmp(code, "AXP", 3))
    return ENGINE_RUBY;
  return -1;
}
int player_look_self(int engine, bool female) {
  for (int h = 0; h < LOOK_HEROES; h++)
    if (HEROES[h].engine == engine && HEROES[h].female == female)
      return h;
  return -1;
}
static int counterpart(int hero) { return player_look_self(HEROES[hero].engine, !HEROES[hero].female); }
const char *player_look_name(int hero) { return hero >= 0 && hero < LOOK_HEROES ? HEROES[hero].label : ""; }
const char *player_look_game(int hero) { return hero >= 0 && hero < LOOK_HEROES ? HEROES[hero].game : ""; }
const char *player_look_key(int hero) { return hero >= 0 && hero < LOOK_HEROES ? HEROES[hero].key : ""; }
int player_look_by_key(const char *key) {
  for (int h = 0; key && h < LOOK_HEROES; h++)
    if (!strcmp(key, HEROES[h].key))
      return h;
  return -1;
}
bool player_look_has_rival(int engine) { return engine == ENGINE_EMERALD || engine == ENGINE_RUBY; }

/* --- the scan -------------------------------------------------------------------------------------------------- */

static uint32_t u32(const uint8_t *b) { return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
static unsigned u16(const uint8_t *b) { return b[0] | (unsigned)b[1] << 8; }
static void put32(uint8_t *out, uint32_t v) {
  for (int i = 0; i < 4; i++)
    out[i] = (uint8_t)(v >> (8 * i));
}

static void on_hit(void *user, int k, size_t off) {
  struct player_scan *s = user;
  int h = PLAYER_LOOK_SIGS[k].hero, p = PLAYER_LOOK_SIGS[k].part;
  int *n = &s->count[h][p];
  for (int i = 0; i < *n; i++)
    if (s->hits[h][p][i] == off)
      return;
  if (*n < PLAYER_LOOK_HITS)
    s->hits[h][p][(*n)++] = (uint32_t)off;
}
static int cmp_u32(const void *a, const void *b) {
  uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
  return x < y ? -1 : x > y;
}
static int cmp_ref(const void *a, const void *b) {
  const struct look_ref *x = a, *y = b;
  if (x->target != y->target)
    return x->target < y->target ? -1 : 1;
  return x->at < y->at ? -1 : x->at > y->at;
}

void player_look_scan(const uint8_t *rom, size_t size, struct player_scan *out) {
  memset(out, 0, sizeof *out);
  out->rom = rom;
  out->size = size;
  const struct pd_blob_sig *sigs[SIG_COUNT];
  for (int i = 0; i < SIG_COUNT; i++)
    sigs[i] = &PLAYER_LOOK_SIGS[i].sig;
  pd_romart_find_all(rom, size, sigs, SIG_COUNT, on_hit, out);
  for (int h = 0; h < LOOK_HEROES; h++)
    for (int p = 0; p < LOOK_PARTS; p++) {
      const struct pd_blob_sig *sig = sig_of(h, p);
      if (!sig || !out->count[h][p])
        continue;
      uint8_t *d = malloc(sig->size);
      if (d && pd_romart_decode(rom, size, out->hits[h][p][0], sig, d))
        out->data[h][p] = d;
      else
        free(d);
    }
  // The words pointing at a graphic: palette table entries ({ptr, tag}), picture tables ({ptr, size, tag}), literal
  // pools.
  uint32_t targets[LOOK_HEROES * LOOK_PARTS * PLAYER_LOOK_HITS];
  int nt = 0;
  for (int h = 0; h < LOOK_HEROES; h++)
    for (int p = 0; p < LOOK_PARTS; p++)
      for (int i = 0; i < out->count[h][p]; i++)
        targets[nt++] = out->hits[h][p][i];
  qsort(targets, (size_t)nt, sizeof *targets, cmp_u32);
  int cap = 0;
  for (size_t o = 0; nt && o + 8 <= size; o += 4) {
    uint32_t w = u32(rom + o);
    if (w >> 25 != 4)
      continue;
    uint32_t off = w - 0x08000000u;
    if (!bsearch(&off, targets, (size_t)nt, sizeof *targets, cmp_u32))
      continue;
    if (out->refCount == cap) {
      cap = cap ? cap * 2 : 256;
      void *r = realloc(out->refs, sizeof *out->refs * (size_t)cap);
      if (!r)
        break;
      out->refs = r;
    }
    out->refs[out->refCount++] = (struct look_ref){off, (uint32_t)o, (uint16_t)u16(rom + o + 4), (uint16_t)u16(rom + o + 6)};
  }
  qsort(out->refs, (size_t)out->refCount, sizeof *out->refs, cmp_ref);
  size_t end = size;
  while (end > 0 && rom[end - 1] == 0xFF)
    end--;
  out->free = end;
}

void player_look_scan_free(struct player_scan *s) {
  for (int h = 0; h < LOOK_HEROES; h++)
    for (int p = 0; p < LOOK_PARTS; p++)
      free(s->data[h][p]);
  free(s->refs);
  memset(s, 0, sizeof *s);
}

bool player_look_scan_has(const struct player_scan *s, int hero) {
  if (hero < 0 || hero >= LOOK_HEROES)
    return false;
  for (int p = 0; p < LOOK_PARTS; p++)
    if (sig_of(hero, p) && !s->data[hero][p])
      return false;
  return true;
}

/* The refs of every copy of HERO's PART, copy by copy. Returns how many (at most MAX). */
static int refs_of(const struct player_scan *s, int hero, int part, struct look_ref *out, int max) {
  int n = 0;
  for (int i = 0; i < s->count[hero][part]; i++) {
    uint32_t t = s->hits[hero][part][i];
    int lo = 0, hi = s->refCount;
    while (lo < hi) {
      int mid = (lo + hi) / 2;
      if (s->refs[mid].target < t)
        lo = mid + 1;
      else
        hi = mid;
    }
    for (int k = lo; k < s->refCount && s->refs[k].target == t && n < max; k++)
      out[n++] = s->refs[k];
  }
  return n;
}

/* --- kept heroes ----------------------------------------------------------------------------------------------- */

static void path_of(char *out, size_t n, const char *root, int hero, int part) {
  char dir[32];
  snprintf(dir, sizeof dir, "%s", HEROES[hero].key);
  for (char *c = dir; *c; c++)
    if (*c >= 'A' && *c <= 'Z')
      *c = (char)(*c - 'A' + 'a');
  if (part < 0)
    snprintf(out, n, "%s/rom-art/look/%s", root, dir);
  else
    snprintf(out, n, "%s/rom-art/look/%s/%s.bin", root, dir, PART_FILES[part]);
}

static bool write_file(const char *path, const uint8_t *data, size_t size) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  bool ok = fwrite(data, 1, size, f) == size;
  ok = fclose(f) == 0 && ok;
  if (ok && pocket_replace(tmp, path))
    return true;
  pocket_remove(tmp);
  return false;
}

static bool hero_kept(const char *root, int hero) {
  char path[1100];
  for (int p = 0; p < LOOK_PARTS; p++) {
    if (!sig_of(hero, p))
      continue;
    path_of(path, sizeof path, root, hero, p);
    if (!pocket_exists(path))
      return false;
  }
  return true;
}

int hero_art_keep(const char *root, const struct player_scan *scan) {
  int kept = 0;
  char path[1100];
  for (int h = 0; h < LOOK_HEROES; h++) {
    if (!player_look_scan_has(scan, h) || hero_kept(root, h))
      continue;
    snprintf(path, sizeof path, "%s/rom-art", root);
    pocket_mkdir(path);
    snprintf(path, sizeof path, "%s/rom-art/look", root);
    pocket_mkdir(path);
    path_of(path, sizeof path, root, h, -1);
    pocket_mkdir(path);
    bool ok = true;
    for (int p = 0; p < LOOK_PARTS && ok; p++) {
      if (!sig_of(h, p))
        continue;
      path_of(path, sizeof path, root, h, p);
      ok = write_file(path, scan->data[h][p], part_size(h, p));
    }
    kept += ok;
  }
  return kept;
}

bool hero_art_load(const char *root, int hero, struct hero_art *out) {
  memset(out, 0, sizeof *out);
  if (hero < 0 || hero >= LOOK_HEROES)
    return false;
  char path[1100];
  for (int p = 0; p < LOOK_PARTS; p++) {
    uint32_t size = part_size(hero, p);
    if (!size)
      continue;
    path_of(path, sizeof path, root, hero, p);
    FILE *f = fopen(path, "rb");
    uint8_t *d = f ? malloc(size + 1) : NULL;
    size_t got = d ? fread(d, 1, size + 1, f) : 0;
    if (f)
      fclose(f);
    if (got != size) {
      free(d);
      hero_art_free(out);
      return false;
    }
    out->part[p] = d;
  }
  return true;
}

void hero_art_free(struct hero_art *a) {
  for (int p = 0; p < LOOK_PARTS; p++)
    free(a->part[p]);
  memset(a, 0, sizeof *a);
}

/* --- frames ---------------------------------------------------------------------------------------------------- */

/* N frames of FB bytes, one after another; D NULL = none (the game's own is kept). */
struct frames {
  uint8_t *d;
  int n, fb;
};
static const struct frames NONE = {NULL, 0, 0};

static struct frames frames_of(const struct hero_art *art, int hero, int part) {
  uint32_t size = part_size(hero, part);
  int fb = frame_bytes(part);
  if (!art->part[part] || !size || !fb)
    return NONE;
  struct frames f = {malloc(size), (int)(size / (uint32_t)fb), fb};
  if (f.d)
    memcpy(f.d, art->part[part], size);
  return f.d ? f : NONE;
}

/* A 16x32 frame (2x4 tiles) centred in a 32x32 one: a blank tile column either side. */
static void widen(const uint8_t *f, uint8_t *out) {
  memset(out, 0, 16 * 32);
  for (int ty = 0; ty < 4; ty++)
    for (int tx = 0; tx < 2; tx++)
      memcpy(out + (ty * 4 + tx + 1) * 32, f + (ty * 2 + tx) * 32, 32);
}
/* A 32x32 frame's middle two tile columns: a 16x32 one. */
static void narrow(const uint8_t *f, uint8_t *out) {
  for (int ty = 0; ty < 4; ty++)
    for (int tx = 0; tx < 2; tx++)
      memcpy(out + (ty * 2 + tx) * 32, f + (ty * 4 + tx + 1) * 32, 32);
}
static int colour(const uint8_t *p, int i) { return p[i * 2] | p[i * 2 + 1] << 8; }
/* FRAME's pixels moved from palette FROM to the nearest colour (by brightness) of TO; 0 stays see-through. */
static void recolour(uint8_t *frame, int size, const uint8_t *from, const uint8_t *to) {
  int map[16] = {0};
  for (int i = 1; i < 16; i++) {
    int c = colour(from, i), lf = 3 * (c & 31) + 6 * ((c >> 5) & 31) + ((c >> 10) & 31), best = 1, bestD = 1 << 30;
    for (int k = 1; k < 16; k++) {
      int t = colour(to, k), lt = 3 * (t & 31) + 6 * ((t >> 5) & 31) + ((t >> 10) & 31), d = abs(lt - lf);
      if (d < bestD) {
        bestD = d;
        best = k;
      }
    }
    map[i] = best;
  }
  for (int i = 0; i < size; i++)
    frame[i] = (uint8_t)(map[frame[i] & 15] | map[(frame[i] >> 4) & 15] << 4);
}

enum frame_map { MAP_NONE, MAP_WIDEN, MAP_NARROW };

/* SRC's frames IDX[0..K), each through MAP; NONE where SRC is or an index is past its end. SRC is freed. */
static struct frames pick(struct frames src, const int *idx, int k, int map) {
  if (!src.d)
    return NONE;
  int fb = map == MAP_WIDEN ? 512 : map == MAP_NARROW ? 256 : src.fb;
  struct frames out = {malloc((size_t)fb * (size_t)(k ? k : 1)), k, fb};
  bool ok = out.d != NULL;
  for (int i = 0; ok && i < k; i++) {
    if (idx[i] < 0 || idx[i] >= src.n || (map == MAP_WIDEN && src.fb != 256) || (map == MAP_NARROW && src.fb != 512)) {
      ok = false;
      break;
    }
    const uint8_t *f = src.d + (size_t)idx[i] * (size_t)src.fb;
    if (map == MAP_WIDEN)
      widen(f, out.d + (size_t)i * 512);
    else if (map == MAP_NARROW)
      narrow(f, out.d + (size_t)i * 256);
    else
      memcpy(out.d + (size_t)i * (size_t)fb, f, (size_t)fb);
  }
  free(src.d);
  if (!ok) {
    free(out.d);
    return NONE;
  }
  return out;
}
static struct frames range_of(struct frames src, int from, int to) {
  if (!src.d || to > src.n || from > to) {
    free(src.d);
    return NONE;
  }
  int idx[64], k = 0;
  for (int i = from; i < to && k < 64; i++)
    idx[k++] = i;
  return pick(src, idx, k, MAP_NONE);
}
/* A then B (both freed); NONE if either is. */
static struct frames concat(struct frames a, struct frames b) {
  if (!a.d || !b.d || a.fb != b.fb) {
    free(a.d);
    free(b.d);
    return NONE;
  }
  struct frames out = {malloc((size_t)(a.n + b.n) * (size_t)a.fb), a.n + b.n, a.fb};
  if (out.d) {
    memcpy(out.d, a.d, (size_t)a.n * (size_t)a.fb);
    memcpy(out.d + (size_t)a.n * (size_t)a.fb, b.d, (size_t)b.n * (size_t)b.fb);
  }
  free(a.d);
  free(b.d);
  return out.d ? out : NONE;
}
#define PICK(src, map, ...)                                                                                            \
  pick(src, (const int[]){__VA_ARGS__}, (int)(sizeof((const int[]){__VA_ARGS__}) / sizeof(int)), map)

/* LOOK's frames (from ART) for one of Emerald's sheets, or its back picture. OWN_UNDERWATER: the dressed hero's Dive
 * palette (FireRed's heroes are recoloured to it). */
static struct frames em(int part, int look, const struct hero_art *art, const uint8_t *ownUnderwater) {
  switch (HEROES[look].engine) {
  case ENGINE_EMERALD:
  case ENGINE_HEART_AND_SOUL:
    return frames_of(art, look, part);
  case ENGINE_RUBY:
    if (part == PART_EM_WALKING)
      return range_of(frames_of(art, look, PART_RS_NORMAL), 0, 9);
    if (part == PART_EM_RUNNING) {
      struct frames f = frames_of(art, look, PART_RS_NORMAL);
      return range_of(f, 9, f.n);
    }
    return frames_of(art, look, part);
  default: // FireRed's
    switch (part) {
    case PART_EM_WALKING:
      return PICK(frames_of(art, look, PART_FR_NORMAL), MAP_NONE, 0, 1, 2, 3, 4, 5, 6, 7, 8);
    // FireRed's run frames (stand, step, step per direction) into Emerald's walking-style order.
    case PART_EM_RUNNING:
      return PICK(frames_of(art, look, PART_FR_SURF_RUN), MAP_NONE, 3, 6, 9, 4, 5, 7, 8, 10, 11);
    case PART_EM_MACH_BIKE:
      return PICK(frames_of(art, look, PART_FR_BIKE), MAP_NONE, 0, 1, 2, 3, 4, 5, 6, 7, 8);
    // Wheelies and hops: the bike's frame facing the same way.
    case PART_EM_ACRO_BIKE:
      return PICK(frames_of(art, look, PART_FR_BIKE), MAP_NONE, 0, 1, 2, 3, 4, 5, 6, 7, 8, 0, 3, 0, 4, 1, 5, 1, 6, 2, 7,
                  2, 8, 3, 4, 5, 6, 7, 8);
    case PART_EM_SURFING:
      return PICK(frames_of(art, look, PART_FR_SURF_RUN), MAP_WIDEN, 0, 0, 1, 1, 2, 2);
    case PART_EM_FIELD_MOVE:
      return PICK(frames_of(art, look, PART_FR_ITEM), MAP_WIDEN, 0, 1, 2, 3, 4);
    case PART_EM_FISHING:
      return PICK(frames_of(art, look, PART_FR_FISH), MAP_NONE, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11);
    case PART_EM_UNDERWATER: {
      const uint8_t *from = art->part[PART_OW_PAL];
      if (!from || !ownUnderwater)
        return NONE;
      struct frames f = PICK(frames_of(art, look, PART_FR_NORMAL), MAP_WIDEN, 0, 1, 2);
      if (f.d)
        recolour(f.d, f.n * f.fb, from, ownUnderwater);
      return f;
    }
    case PART_EM_WATERING:
      return PICK(frames_of(art, look, PART_FR_NORMAL), MAP_WIDEN, 0, 0, 1, 1, 2, 2);
    case PART_EM_DECORATING:
      return PICK(frames_of(art, look, PART_FR_NORMAL), MAP_NONE, 0);
    // Emerald's throw: ready (0), wind-up (1), throw (2), standing (3); FireRed's stands on 0, throws 1-4.
    case PART_BACK:
      return PICK(frames_of(art, look, PART_BACK), MAP_NONE, 1, 2, 4, 0);
    default:
      return NONE;
    }
  }
}

/* PART's frames for ME's sheet, made from LOOK's graphics (ART): the same sheet as is within one engine, the games'
 * frames matched up by their animations across, through Emerald's sheets. NONE leaves the game's own. */
static struct frames sheet(int part, int me, int look, const struct hero_art *art, const uint8_t *ownUnderwater) {
  if (HEROES[me].engine == HEROES[look].engine)
    return frames_of(art, look, part);
  switch (HEROES[me].engine) {
  case ENGINE_EMERALD:
    return em(part, look, art, ownUnderwater);
  case ENGINE_RUBY:
    if (part == PART_RS_NORMAL)
      return concat(em(PART_EM_WALKING, look, art, ownUnderwater), em(PART_EM_RUNNING, look, art, ownUnderwater));
    return em(part, look, art, ownUnderwater);
  case ENGINE_FIRERED:
    switch (part) {
    case PART_FR_NORMAL:
      return em(PART_EM_WALKING, look, art, ownUnderwater);
    // Surfing (sitting, by direction), the run frames, then the two of the head shake (walking in place).
    case PART_FR_SURF_RUN: {
      struct frames surf = PICK(em(PART_EM_SURFING, look, art, ownUnderwater), MAP_NARROW, 0, 2, 4);
      struct frames run = PICK(em(PART_EM_RUNNING, look, art, ownUnderwater), MAP_NONE, 0, 3, 4, 1, 5, 6, 2, 7, 8);
      struct frames shake = PICK(em(PART_EM_WALKING, look, art, ownUnderwater), MAP_NONE, 3, 4);
      return concat(concat(surf, run), shake);
    }
    case PART_FR_BIKE:
      return em(PART_EM_MACH_BIKE, look, art, ownUnderwater);
    // The field move, then the VS Seeker's raised arm (no such frames in Emerald: the field move's).
    case PART_FR_ITEM:
      return PICK(em(PART_EM_FIELD_MOVE, look, art, ownUnderwater), MAP_NARROW, 0, 1, 2, 3, 4, 2, 3, 4, 4);
    case PART_FR_FISH:
      return em(PART_EM_FISHING, look, art, ownUnderwater);
    case PART_FR_VS_SEEKER_BIKE:
      return PICK(em(PART_EM_MACH_BIKE, look, art, ownUnderwater), MAP_NONE, 0, 0, 0, 0, 0, 0);
    case PART_BACK:
      return PICK(em(PART_BACK, look, art, ownUnderwater), MAP_NONE, 3, 0, 1, 1, 2);
    default:
      return NONE;
    }
  default: // Heart and Soul's: never dressed up
    return NONE;
  }
}

/* --- palettes -------------------------------------------------------------------------------------------------- */

/* A reflection palette for a hero who has none (Ruby / Sapphire's): PAL washed toward the water. */
static void reflect(const uint8_t *pal, uint8_t *out) {
  for (int i = 0; i < 16; i++) {
    int c = colour(pal, i);
    int r = ((c & 31) * 3 + 25 * 2) / 5, g = (((c >> 5) & 31) * 3 + 27 * 2) / 5, b = (((c >> 10) & 31) * 3 + 29 * 2) / 5;
    int v = i == 0 ? c : r | g << 5 | b << 10;
    out[i * 2] = (uint8_t)v;
    out[i * 2 + 1] = (uint8_t)(v >> 8);
  }
}

/* The overworld palette and reflection palette ME's slot takes, and how the look's pixels map onto it. */
struct worn {
  uint8_t pal[32], refl[32];
  int map[16];
};

static int shared_of(int engine, const int **out) {
  switch (engine) {
  case ENGINE_FIRERED:
    *out = SHARED_FIRERED;
    return (int)(sizeof SHARED_FIRERED / sizeof *SHARED_FIRERED);
  case ENGINE_EMERALD:
    *out = SHARED_EMERALD;
    return (int)(sizeof SHARED_EMERALD / sizeof *SHARED_EMERALD);
  case ENGINE_RUBY:
    *out = SHARED_RUBY;
    return (int)(sizeof SHARED_RUBY / sizeof *SHARED_RUBY);
  default:
    *out = NULL;
    return 0;
  }
}

/* SRC_PAL / SRC_REFL into ME's slot around its shared colours (the surf blob, shadows and warp arrows draw with them),
 * COUNTS how often the picture uses each colour: the most used get a slot of their own first, exact matches go onto the
 * kept ones, and with no slot left a colour joins the nearest one there is. */
static bool wear_with(const struct player_scan *s, int me, const uint8_t *srcPal, const uint8_t *srcRefl,
                      const int counts[16], struct worn *w) {
  const uint8_t *ownPal = s->data[me][PART_OW_PAL];
  if (!ownPal)
    return false;
  memcpy(w->pal, ownPal, 32);
  if (s->data[me][PART_OW_REFLECTION_PAL])
    memcpy(w->refl, s->data[me][PART_OW_REFLECTION_PAL], 32);
  else
    reflect(w->pal, w->refl);
  const int *kept;
  int nk = shared_of(HEROES[me].engine, &kept);
  for (int i = 0; i < 16; i++)
    w->map[i] = -1;
  w->map[0] = 0;
  int used[15], nu = 0;
  for (int i = 1; i < 16; i++)
    if (counts[i] > 0)
      used[nu++] = i;
  // Most used first (a stable sort, as the app's).
  for (int a = 1; a < nu; a++)
    for (int b = a; b > 0 && counts[used[b]] > counts[used[b - 1]]; b--) {
      int t = used[b];
      used[b] = used[b - 1];
      used[b - 1] = t;
    }
  for (int u = 0; u < nu; u++)
    for (int k = 0; k < nk; k++)
      if (colour(w->pal, kept[k]) == colour(srcPal, used[u])) {
        w->map[used[u]] = kept[k];
        break;
      }
  int freeSlots[15], nf = 0, ff = 0;
  for (int i = 1; i < 16; i++) {
    bool shared = false;
    for (int k = 0; k < nk; k++)
      shared |= kept[k] == i;
    if (!shared)
      freeSlots[nf++] = i;
  }
  int taken[16], nt = 0;
  for (int k = 0; k < nk; k++)
    taken[nt++] = kept[k];
  int rest[15], nr = 0;
  for (int u = 0; u < nu; u++)
    if (w->map[used[u]] < 0)
      rest[nr++] = used[u];
  for (int r = 0; r < nr; r++) {
    int i = rest[r];
    if (ff < nf) {
      int slot = freeSlots[ff++];
      w->pal[slot * 2] = srcPal[i * 2];
      w->pal[slot * 2 + 1] = srcPal[i * 2 + 1];
      w->refl[slot * 2] = srcRefl[i * 2];
      w->refl[slot * 2 + 1] = srcRefl[i * 2 + 1];
      w->map[i] = slot;
      taken[nt++] = slot;
    } else {
      int best = -1, bestD = 0, b = colour(srcPal, i);
      for (int t = 0; t < nt; t++) {
        int a = colour(w->pal, taken[t]);
        int dr = (a & 31) - (b & 31), dg = ((a >> 5) & 31) - ((b >> 5) & 31), db = ((a >> 10) & 31) - ((b >> 10) & 31);
        int d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
        if (best < 0 || d < bestD) {
          best = taken[t];
          bestD = d;
        }
      }
      w->map[i] = best < 0 ? 0 : best;
    }
  }
  for (int i = 0; i < 16; i++)
    if (w->map[i] < 0)
      w->map[i] = 0;
  return true;
}

/* The palettes ME's slot takes to wear LOOK (ART). Within one game a hero's own palette works as is. */
static bool wear(const struct player_scan *s, int me, int look, const struct hero_art *art, struct worn *w) {
  const uint8_t *srcPal = art->part[PART_OW_PAL];
  if (!srcPal)
    return false;
  uint8_t madeRefl[32];
  const uint8_t *srcRefl = art->part[PART_OW_REFLECTION_PAL];
  if (!srcRefl) {
    reflect(srcPal, madeRefl);
    srcRefl = madeRefl;
  }
  if (HEROES[me].engine == HEROES[look].engine) {
    memcpy(w->pal, srcPal, 32);
    memcpy(w->refl, srcRefl, 32);
    for (int i = 0; i < 16; i++)
      w->map[i] = i;
    return true;
  }
  int counts[16] = {0};
  for (int p = 0; p < LOOK_PARTS; p++) {
    if (!PART_W[p] || p == PART_BACK || p == PART_EM_UNDERWATER || !art->part[p])
      continue;
    uint32_t size = part_size(look, p);
    for (uint32_t i = 0; i < size; i++) {
      counts[art->part[p][i] & 15]++;
      counts[(art->part[p][i] >> 4) & 15]++;
    }
  }
  return wear_with(s, me, srcPal, srcRefl, counts, w);
}

static bool same32(const uint8_t *a, const uint8_t *b) { return !memcmp(a, b, 32); }

/* The palettes to put right after the ROM changed or a state loaded: whatever ME's slot held in another look (KNOWN's,
 * or the game's own) becomes WORN's, or the game's own with WORN NULL. Appends to OUT (at most 2). */
static void settle(const struct player_scan *s, int me, const struct worn *worn, const struct hero_art *known,
                   struct look_pal *out, int *n) {
  const uint8_t *ownPal = s->data[me][PART_OW_PAL], *ownRefl = s->data[me][PART_OW_REFLECTION_PAL];
  if (!ownPal)
    return;
  struct worn all[LOOK_HEROES];
  int na = 0;
  for (int h = 0; h < LOOK_HEROES; h++)
    if (h != me && wear(s, me, h, &known[h], &all[na]))
      na++;
  for (int which = 0; which < 2; which++) {
    const uint8_t *own = which ? ownRefl : ownPal;
    if (!own)
      continue;
    const uint8_t *to = worn ? (which ? worn->refl : worn->pal) : own;
    struct look_pal p = {malloc(32 * (size_t)(na + 1)), 0, {0}};
    if (!p.from)
      continue;
    memcpy(p.to, to, 32);
    for (int i = 0; i <= na; i++) {
      const uint8_t *c = i < na ? (which ? all[i].refl : all[i].pal) : own;
      bool dup = same32(c, to);
      for (int j = 0; !dup && j < p.n; j++)
        dup = same32(c, p.from + j * 32);
      if (!dup)
        memcpy(p.from + 32 * p.n++, c, 32);
    }
    if (p.n)
      out[(*n)++] = p;
    else
      free(p.from);
  }
}

/* settle for the player's slot and, in a game with a rival, the rival's: a palette the other slot now takes isn't
 * swapped (a same-game swap would turn it straight back). */
static void settle_both(const struct player_scan *s, int me, const struct worn *worn, const struct worn *rivalWorn,
                        const struct hero_art *known, struct player_patch *out) {
  struct look_pal mine[2], theirs[2];
  int nm = 0, nt = 0;
  settle(s, me, worn, known, mine, &nm);
  int other = counterpart(me);
  if (!player_look_has_rival(HEROES[me].engine) || other < 0 || !player_look_scan_has(s, other)) {
    for (int i = 0; i < nm; i++)
      out->pals[out->palCount++] = mine[i];
    return;
  }
  settle(s, other, rivalWorn, known, theirs, &nt);
  for (int side = 0; side < 2; side++) {
    struct look_pal *list = side ? theirs : mine, *taken = side ? mine : theirs;
    int n = side ? nt : nm, tn = side ? nm : nt;
    for (int i = 0; i < n; i++) {
      struct look_pal *p = &list[i];
      int k = 0;
      for (int j = 0; j < p->n; j++) {
        bool drop = false;
        for (int t = 0; t < tn; t++)
          drop |= same32(taken[t].to, p->from + j * 32);
        if (!drop)
          memmove(p->from + 32 * k++, p->from + j * 32, 32);
      }
      p->n = k;
    }
  }
  for (int i = 0; i < nm + nt; i++) {
    struct look_pal *p = i < nm ? &mine[i] : &theirs[i - nm];
    if (p->n)
      out->pals[out->palCount++] = *p;
    else
      free(p->from);
  }
}

/* --- dressing up ----------------------------------------------------------------------------------------------- */

/* DATA as a GBA LZ77 stream with no back-references (8 literals after each zero flag byte), padded to 4 bytes. */
static uint8_t *lz_literal(const uint8_t *data, uint32_t size, uint32_t *outLen) {
  uint32_t cap = 4 + size + (size + 7) / 8 + 4;
  uint8_t *out = malloc(cap);
  if (!out)
    return NULL;
  uint32_t n = 0;
  out[n++] = 0x10;
  out[n++] = (uint8_t)size;
  out[n++] = (uint8_t)(size >> 8);
  out[n++] = (uint8_t)(size >> 16);
  for (uint32_t i = 0; i < size; i += 8) {
    out[n++] = 0;
    uint32_t k = size - i < 8 ? size - i : 8;
    memcpy(out + n, data + i, k);
    n += k;
  }
  while (n % 4)
    out[n++] = 0;
  *outLen = n;
  return out;
}

static void remap(uint8_t *frame, size_t size, const int map[16]) {
  for (size_t i = 0; i < size; i++)
    frame[i] = (uint8_t)(map[frame[i] & 15] | map[(frame[i] >> 4) & 15] << 4);
}

#define MAX_REFS 64

/* Compressed graphics: written whole into the empty tail (an all-literal LZ77 stream), the SITES pointing at the
 * game's own moved there. */
static void repoint(const struct player_scan *s, struct look_writes *ws, uint32_t *free_, const uint8_t *data,
                    uint32_t size, const struct look_ref *sites, int n) {
  if (!n)
    return;
  uint32_t len;
  uint8_t *stream = lz_literal(data, size, &len);
  if (!stream)
    return;
  uint32_t at = *free_;
  if ((size_t)at + len <= s->size) {
    *free_ = (at + len + 3) & ~3u;
    look_writes_add(ws, at, stream, len);
    uint8_t ptr[4];
    put32(ptr, 0x08000000u + at);
    for (int i = 0; i < n; i++)
      look_writes_add(ws, sites[i].at, ptr, 4);
  }
  free(stream);
}

/* The overworld palette goes in where the object-event palette table gives the hero's TAG (the same 32 bytes may sit
 * elsewhere for something else). False where no copy has that entry. */
static bool pal_by_tag(const struct player_scan *s, int me, int part, unsigned tag, const uint8_t *data,
                       struct look_writes *ws) {
  bool any = false;
  for (int i = 0; i < s->count[me][part]; i++) {
    uint32_t h = s->hits[me][part][i];
    for (int k = 0; k < s->refCount; k++)
      if (s->refs[k].target == h && s->refs[k].half0 == tag) {
        look_writes_add(ws, h, data, 32);
        any = true;
        break;
      }
  }
  return any;
}

/* ME's graphics as LOOK's (ART) into WS; compressed ones go in the tail from *FREE_. False: not this ROM. */
static bool dress(const struct player_scan *s, int me, int look, const struct hero_art *art, struct look_writes *ws,
                  uint32_t *free_, struct worn *w) {
  if (!wear(s, me, look, art, w))
    return false;
  unsigned owTag = HEROES[me].female ? 0x1110 : 0x1100;
  if (!pal_by_tag(s, me, PART_OW_PAL, owTag, w->pal, ws))
    return false;
  pal_by_tag(s, me, PART_OW_REFLECTION_PAL, owTag + 1, w->refl, ws);

  struct look_ref refs[MAX_REFS];
  // Sheets and the back picture, frame by frame: the overworld frames in the worn palette's colours.
  for (int part = 0; part < LOOK_PARTS; part++) {
    const struct pd_blob_sig *sig = sig_of(me, part);
    if (!PART_W[part] || !sig || !s->count[me][part])
      continue;
    struct frames f = sheet(part, me, look, art, s->data[me][PART_UNDERWATER_PAL]);
    if (!f.d)
      continue;
    size_t size = (size_t)f.n * (size_t)f.fb;
    if (part != PART_BACK && part != PART_EM_UNDERWATER)
      remap(f.d, size, w->map);
    if (size == sig->size) {
      if (sig->lz)
        repoint(s, ws, free_, f.d, sig->size, refs, refs_of(s, me, part, refs, MAX_REFS));
      else
        for (int i = 0; i < s->count[me][part]; i++)
          look_writes_add(ws, s->hits[me][part][i], f.d, sig->size);
    }
    free(f.d);
  }
  // The region map head's palette: the copy nearest the head itself.
  if (s->count[me][PART_MAP_HEAD] && art->part[PART_MAP_HEAD_PAL] && s->count[me][PART_MAP_HEAD_PAL]) {
    uint32_t head = s->hits[me][PART_MAP_HEAD][0], best = 0;
    long bestD = -1;
    for (int i = 0; i < s->count[me][PART_MAP_HEAD_PAL]; i++) {
      uint32_t h = s->hits[me][PART_MAP_HEAD_PAL][i];
      long d = labs((long)h - (long)head);
      if (bestD < 0 || d < bestD) {
        bestD = d;
        best = h;
      }
    }
    look_writes_add(ws, best, art->part[PART_MAP_HEAD_PAL], 32);
  }

  // The trainer pictures' palettes, told apart by the tables' tags: the front one's is the tag its picture's entry
  // ({ptr, 0x800, tag}) carries. Ruby / Sapphire give the front and back entries the same tag and data, so there the
  // back one is the entry 24 bytes past the hero's back picture entry.
  struct look_ref front[MAX_REFS], backPal[MAX_REFS], backSites[MAX_REFS], frontSites[MAX_REFS];
  int nFront = refs_of(s, me, PART_FRONT, front, MAX_REFS), nBackPal = refs_of(s, me, PART_BACK_PAL, backPal, MAX_REFS);
  int nBack = 0, nFrontSites = 0;
  unsigned frontTag = (unsigned)HEROES[me].frontTag;
  for (int i = 0; i < nFront; i++)
    if (front[i].half0 == 0x800) {
      frontTag = front[i].half1;
      break;
    }
  if (HEROES[me].engine == ENGINE_RUBY) {
    int nb = refs_of(s, me, PART_BACK, refs, MAX_REFS);
    for (int i = 0; i < nBackPal; i++)
      for (int k = 0; k < nb; k++)
        if (backPal[i].at == refs[k].at + 24) {
          backSites[nBack++] = backPal[i];
          break;
        }
  } else
    for (int i = 0; i < nBackPal; i++)
      if (backPal[i].half0 == (unsigned)HEROES[me].backTag)
        backSites[nBack++] = backPal[i];
  struct look_ref frontPal[MAX_REFS];
  int nFrontPal = refs_of(s, me, PART_FRONT_PAL, frontPal, MAX_REFS);
  for (int i = 0; i < nFrontPal; i++) {
    bool back = false;
    for (int k = 0; k < nBack; k++)
      back |= backSites[k].at == frontPal[i].at;
    if (frontPal[i].half0 == frontTag && !back)
      frontSites[nFrontSites++] = frontPal[i];
  }
  if (art->part[PART_FRONT])
    repoint(s, ws, free_, art->part[PART_FRONT], part_size(look, PART_FRONT), front, nFront);
  if (art->part[PART_FRONT_PAL])
    repoint(s, ws, free_, art->part[PART_FRONT_PAL], 32, frontSites, nFrontSites);
  if (art->part[PART_BACK_PAL])
    repoint(s, ws, free_, art->part[PART_BACK_PAL], 32, backSites, nBack);
  const struct pd_blob_sig *head = sig_of(me, PART_MAP_HEAD);
  if (head && art->part[PART_MAP_HEAD]) {
    if (head->lz)
      repoint(s, ws, free_, art->part[PART_MAP_HEAD], part_size(look, PART_MAP_HEAD), refs,
              refs_of(s, me, PART_MAP_HEAD, refs, MAX_REFS));
    else if (part_size(look, PART_MAP_HEAD) == head->size)
      for (int i = 0; i < s->count[me][PART_MAP_HEAD]; i++)
        look_writes_add(ws, s->hits[me][PART_MAP_HEAD][i], art->part[PART_MAP_HEAD], head->size);
  }
  return true;
}

bool player_look_build(const struct player_scan *s, int me, int look, const struct hero_art known[LOOK_HEROES],
                       bool rival, struct player_patch *out) {
  memset(out, 0, sizeof *out);
  if (me < 0 || me >= LOOK_HEROES || me == look || !player_look_scan_has(s, me))
    return false;
  if (look < 0) {
    // The game's own: no blocks, any palette a state left from another look put back.
    settle_both(s, me, NULL, NULL, known, out);
    memcpy(out->playerPal, s->data[me][PART_OW_PAL], 32);
    out->hasPlayerPal = true;
    return true;
  }
  if (look >= LOOK_HEROES)
    return false;
  struct look_writes ws = {0};
  uint32_t free_ = (uint32_t)((s->free + 0x103) & ~(size_t)3);
  struct worn w, rw;
  if (!dress(s, me, look, &known[look], &ws, &free_, &w)) {
    look_writes_free(&ws);
    return false;
  }
  bool rivalOn = false;
  if (rival && player_look_has_rival(HEROES[me].engine)) {
    int other = counterpart(me), otherLook = counterpart(look);
    if (other >= 0 && otherLook >= 0 && other != otherLook && known[otherLook].part[PART_OW_PAL] &&
        player_look_scan_has(s, other)) {
      struct look_writes rws = {0};
      if (dress(s, other, otherLook, &known[otherLook], &rws, &free_, &rw)) {
        for (int i = 0; i < rws.n; i++)
          look_writes_add(&ws, rws.w[i].at, rws.w[i].data, rws.w[i].size);
        rivalOn = true;
      }
      look_writes_free(&rws);
    }
  }
  bool ok = look_merge(s->rom, s->size, &ws, &out->blocks);
  look_writes_free(&ws);
  if (!ok)
    return false;
  settle_both(s, me, &w, rivalOn ? &rw : NULL, known, out);
  memcpy(out->playerPal, w.pal, 32);
  out->hasPlayerPal = true;
  return true;
}

void player_patch_free(struct player_patch *p) {
  look_patch_free(&p->blocks);
  for (int i = 0; i < p->palCount; i++)
    free(p->pals[i].from);
  memset(p, 0, sizeof *p);
}
