/* IMPORT SAVES (save_import.h). GPL-3.0, see ../NOTICE. */
#include "save_import.h"
#include "pocket_os.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

int si_system_of(const char *file) {
  const char *dot = strrchr(file, '.');
  if (!dot)
    return SI_NONE;
  static const char *const gba[] = {".gba", ".agb", ".bin"}, *const gb[] = {".gb", ".gbc", ".sgb", ".cgb"},
                           *const n3ds[] = {".3ds", ".cci", ".cxi", ".app", ".cia"};
  for (size_t i = 0; i < sizeof gba / sizeof *gba; i++)
    if (!strcasecmp(dot, gba[i]))
      return SI_GBA;
  for (size_t i = 0; i < sizeof gb / sizeof *gb; i++)
    if (!strcasecmp(dot, gb[i]))
      return SI_GB;
  if (!strcasecmp(dot, ".nds") || !strcasecmp(dot, ".dsi"))
    return SI_NDS;
  for (size_t i = 0; i < sizeof n3ds / sizeof *n3ds; i++)
    if (!strcasecmp(dot, n3ds[i]))
      return SI_N3DS;
  return SI_NONE;
}

bool si_is_save_file(const char *file) {
  const char *dot = strrchr(file, '.');
  if (!dot || dot == file)
    return false;
  static const char *const ext[] = {".sav", ".srm", ".dsv", ".duc", ".sa1", ".fla", ".eep", ".sra"};
  for (size_t i = 0; i < sizeof ext / sizeof *ext; i++)
    if (!strcasecmp(dot, ext[i]))
      return true;
  return false;
}

const char *si_result_text(int r) {
  switch (r) {
  case SI_EMPTY:
    return "This save is empty: the game was never saved in it.";
  case SI_TOO_SMALL:
    return "This file is too small to be a save.";
  case SI_TOO_BIG:
    return "This file is too big for this game's save.";
  case SI_WRONG_SIZE:
    return "This save is a different size from this game's own save, so it belongs to another game.";
  case SI_UNREADABLE:
    return "This file couldn't be read as a save (RetroArch's newer compressed saves can't be opened yet: turn "
           "SaveRAM Compression off there and save again).";
  default:
    return "";
  }
}

/* --- unwrapping --- */
static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static void said(char *fixed, size_t size, const char *what) {
  size_t l = strlen(fixed);
  if (l + 3 < size)
    snprintf(fixed + l, size - l, "%s%s", l ? ", " : "", what);
}

/* RetroArch's RZIP (libretro-common rzip_stream.c): "#RZIPv" version "#", chunk size u32, total size u64, then chunks
 * of a u32 length and a zlib stream. Version 1 only (2 holds Zstandard frames). NULL when IN isn't RZIP; *BAD when it
 * is but can't be unpacked. */
static unsigned char *rzip_unpack(const unsigned char *in, size_t n, size_t *outN, bool *bad) {
  *bad = false;
  if (n < 8 || memcmp(in, "#RZIPv", 6) || in[7] != '#')
    return NULL;
  *bad = true;
  if (in[6] != 1 || n < 20)
    return NULL;
  uint32_t chunk = le32(in + 8);
  uint64_t total = le32(in + 12) | (uint64_t)le32(in + 16) << 32;
  if (!chunk || !total || total > 32u << 20)
    return NULL;
  unsigned char *out = malloc((size_t)total);
  if (!out)
    return NULL;
  size_t have = 0, p = 20;
  while (have < total) {
    if (p + 4 > n)
      goto fail;
    uint32_t len = le32(in + p);
    p += 4;
    if (!len || len > n - p)
      goto fail;
    z_stream z;
    memset(&z, 0, sizeof z);
    if (inflateInit(&z) != Z_OK)
      goto fail;
    z.next_in = (Bytef *)(in + p);
    z.avail_in = len;
    z.next_out = out + have;
    z.avail_out = (uInt)(total - have);
    int r = inflate(&z, Z_FINISH);
    size_t made = (size_t)(total - have) - z.avail_out;
    inflateEnd(&z);
    if ((r != Z_STREAM_END && r != Z_BUF_ERROR) || !made)
      goto fail;
    have += made;
    p += len;
  }
  *bad = false;
  *outN = (size_t)total;
  return out;
fail:
  free(out);
  return NULL;
}

/* NO$GBA's .sav: "NocashGbaBackupMediaSavDataFile" 1Ah, "SRAM" at 40h, then the method at 44h: 0 = the size at 48h
 * and the bytes from 4Ch; 1 = its run-length packing (unpacked size at 4Ch, data from 50h: 00 ends, 80h a byte and a
 * u16 count, 81h..FFh n - 80h copies of a byte, 01h..7Fh that many bytes as they are). As DeSmuME reads them. */
static unsigned char *nocash_unpack(const unsigned char *in, size_t n, size_t *outN, bool *bad) {
  static const char id[] = "NocashGbaBackupMediaSavDataFile";
  *bad = false;
  if (n < 0x50 || memcmp(in, id, 31) || in[31] != 0x1A)
    return NULL;
  *bad = true;
  if (memcmp(in + 0x40, "SRAM", 4))
    return NULL;
  uint32_t method = le32(in + 0x44);
  if (method == 0) {
    uint32_t size = le32(in + 0x48);
    if (!size || size > n - 0x4C)
      return NULL;
    unsigned char *out = malloc(size);
    if (!out)
      return NULL;
    memcpy(out, in + 0x4C, size);
    *bad = false;
    *outN = size;
    return out;
  }
  if (method != 1)
    return NULL;
  uint32_t size = le32(in + 0x4C);
  if (!size || size > 16u << 20)
    return NULL;
  unsigned char *out = malloc(size);
  if (!out)
    return NULL;
  size_t s = 0x50, d = 0;
  for (;;) {
    if (s >= n)
      goto fail;
    unsigned cc = in[s];
    if (!cc)
      break;
    if (cc == 0x80) {
      if (s + 4 > n)
        goto fail;
      unsigned count = in[s + 2] | in[s + 3] << 8;
      if (count > size - d)
        goto fail;
      memset(out + d, in[s + 1], count);
      d += count, s += 4;
    } else if (cc > 0x80) {
      cc -= 0x80;
      if (s + 2 > n || cc > size - d)
        goto fail;
      memset(out + d, in[s + 1], cc);
      d += cc, s += 2;
    } else {
      if (s + 1 + cc > n || cc > size - d)
        goto fail;
      memcpy(out + d, in + s + 1, cc);
      d += cc, s += 1 + cc;
    }
  }
  if (d != size)
    goto fail;
  *bad = false;
  *outN = size;
  return out;
fail:
  free(out);
  return NULL;
}

static const char DESMUME_SNIP[] = "|<--Snip above here to create a raw sav by excluding this DeSmuME savedata footer:";
static const char DESMUME_END[] = "|-DESMUME SAVE-|";

/* How many bytes of IN come before DeSmuME's (and DraStic's) footer; N when there's none. */
static size_t desmume_cut(const unsigned char *in, size_t n) {
  size_t end = sizeof DESMUME_END - 1, snip = sizeof DESMUME_SNIP - 1;
  if (n < end + snip || memcmp(in + n - end, DESMUME_END, end))
    return n;
  // The snip line sits 24 bytes (six u32s) before the end mark; look back a little further for older footers.
  for (size_t back = end + snip; back <= n && back <= end + snip + 64; back++)
    if (!memcmp(in + n - back, DESMUME_SNIP, snip))
      return n - back;
  return n;
}

static bool all_same(const unsigned char *p, size_t n, unsigned char b) {
  for (size_t i = 0; i < n; i++)
    if (p[i] != b)
      return false;
  return true;
}

static void size_words(size_t n, char *out, size_t size) {
  if (n >= 1024 * 1024 && n % (1024 * 1024) == 0)
    snprintf(out, size, "%zu MB", n / (1024 * 1024));
  else if (n >= 1024)
    snprintf(out, size, "%zu KB", n / 1024);
  else
    snprintf(out, size, "%zu BYTES", n);
}

size_t si_nds_cart_save_size(const unsigned char *head, size_t n) {
  // melonDS's ROMList.cpp: IMWE is flash of 1 MB (save type 7). Boundless Black 2 runs under that code and keeps its own
  // blocks (the added species' Pokedex among them) in the second half; Black 2 (IREO) has 512 KB, so other emulators
  // give the hack that.
  if (n >= 16 && !memcmp(head + 12, "IMWE", 4))
    return 1048576;
  return 0;
}

static int convert(int system, const unsigned char *in, size_t n, size_t want, bool cart, unsigned char **out,
                   size_t *outN, char *fixed, size_t fixedSize);
int si_convert(int system, const unsigned char *in, size_t n, size_t want, unsigned char **out, size_t *outN,
               char *fixed, size_t fixedSize) {
  return convert(system, in, n, want, false, out, outN, fixed, fixedSize);
}
int si_convert_cart(const unsigned char *in, size_t n, size_t cart, unsigned char **out, size_t *outN, char *fixed,
                    size_t fixedSize) {
  return convert(SI_NDS, in, n, cart, true, out, outN, fixed, fixedSize);
}

static int convert(int system, const unsigned char *in, size_t n, size_t want, bool cart, unsigned char **out,
                   size_t *outN, char *fixed, size_t fixedSize) {
  *out = NULL;
  *outN = 0;
  if (fixedSize)
    fixed[0] = 0;
  unsigned char *buf = NULL; // what's been unwrapped so far, when it's no longer IN
  const unsigned char *p = in;
  bool bad;
  size_t un = 0;
  unsigned char *u = rzip_unpack(p, n, &un, &bad);
  if (bad)
    return SI_UNREADABLE;
  if (u) {
    buf = u, p = u, n = un;
    said(fixed, fixedSize, "unpacked RetroArch's compressed save");
  }
  u = nocash_unpack(p, n, &un, &bad);
  if (bad) {
    free(buf);
    return SI_UNREADABLE;
  }
  if (u) {
    free(buf);
    buf = u, p = u, n = un;
    said(fixed, fixedSize, "took off NO$GBA's header");
  }
  if (n > 0xA4 && !memcmp(p, "ARDS000000000001", 16)) { // an Action Replay DS .duc
    p += 0xA4, n -= 0xA4;
    said(fixed, fixedSize, "took off the Action Replay header");
  }
  size_t cut = desmume_cut(p, n);
  if (cut != n) {
    n = cut;
    said(fixed, fixedSize, "took off DeSmuME's footer");
  }
  if (n < 512) {
    free(buf);
    return n ? SI_TOO_SMALL : SI_EMPTY;
  }
  if (all_same(p, n, 0xFF) || all_same(p, n, 0x00)) {
    free(buf);
    return SI_EMPTY;
  }
  // The chip sizes; a GBA save may carry mGBA's / VBA's 16-byte clock after it, a Game Boy save a 44 or 48-byte one.
  static const size_t gbaSizes[] = {512, 8192, 32768, 65536, 131072},
                      gbSizes[] = {512, 2048, 8192, 32768, 65536, 131072},
                      ndsSizes[] = {512, 8192, 65536, 131072, 262144, 524288, 1048576, 2097152, 4194304, 8388608,
                                    16777216, 33554432};
  const size_t *sizes = system == SI_GB ? gbSizes : system == SI_NDS ? ndsSizes : gbaSizes;
  size_t count = system == SI_GB    ? sizeof gbSizes / sizeof *gbSizes
                 : system == SI_NDS ? sizeof ndsSizes / sizeof *ndsSizes
                                    : sizeof gbaSizes / sizeof *gbaSizes;
  size_t target = 0, keep = n; // the chip's size; how much of the file to keep (the chip and a clock after it)
  for (size_t i = 0; i < count && !target; i++) {
    size_t s = sizes[i];
    if (n == s)
      target = s;
    else if (system == SI_GBA && n == s + 16)
      target = s; // the clock stays: mGBA reads it
    else if (system == SI_GB && (n == s + 44 || n == s + 48))
      target = s;
  }
  if (system == SI_NDS && want) { // melonDS takes only a save of the cart's own size
    size_t data = target ? target : n;
    if (data > want) {
      if (!all_same(p + want, data - want, 0xFF) && !all_same(p + want, data - want, 0x00)) {
        free(buf);
        return SI_WRONG_SIZE;
      }
      said(fixed, fixedSize, "cut to your save's size (the rest was blank)");
    } else if (data < want) {
      char w[32];
      size_words(want, w, sizeof w);
      char text[64];
      snprintf(text, sizeof text, cart ? "filled out to %s" : "filled out to %s like your save", w);
      said(fixed, fixedSize, text);
    }
    target = want, keep = n < want ? n : want;
  } else if (!target) {
    size_t largest = sizes[count - 1];
    if (n > largest + 64) {
      free(buf);
      return SI_TOO_BIG;
    }
    size_t below = 0, above = 0;
    for (size_t i = 0; i < count; i++) {
      if (sizes[i] <= n)
        below = sizes[i];
      if (!above && sizes[i] >= n)
        above = sizes[i];
    }
    if (below && n - below <= 64) { // a few bytes too many: something an emulator added after the save
      target = keep = below;
      said(fixed, fixedSize, "dropped extra bytes after the save");
    } else {
      target = above ? above : largest;
      keep = n < target ? n : target;
      char w[32], text[64];
      size_words(target, w, sizeof w);
      snprintf(text, sizeof text, "filled out to %s", w);
      said(fixed, fixedSize, text);
    }
  }
  size_t total = keep > target ? keep : target; // a clock after the chip stays
  unsigned char *made = malloc(total);
  if (!made) {
    free(buf);
    return SI_UNREADABLE;
  }
  memset(made, 0xFF, total);
  memcpy(made, p, keep);
  free(buf);
  *out = made;
  *outN = total;
  return SI_OK;
}

/* --- names --- */
void si_name_key(const char *file, char *out, size_t n) {
  const char *name = file;
  for (const char *s = file; *s; s++)
    if (*s == '/' || *s == '\\')
      name = s + 1;
  const char *dot = strrchr(name, '.');
  size_t len = dot && dot != name ? (size_t)(dot - name) : strlen(name);
  // Words first (letters and digits), lower case, brackets left out.
  char words[512];
  size_t w = 0;
  int depth = 0;
  for (size_t i = 0; i < len && w + 2 < sizeof words; i++) {
    unsigned char c = (unsigned char)name[i];
    if (c == '(' || c == '[' || c == '{') {
      depth++;
      continue;
    }
    if (c == ')' || c == ']' || c == '}') {
      if (depth)
        depth--;
      continue;
    }
    if (depth)
      continue;
    if (c == 0xC3 && i + 1 < len && ((unsigned char)name[i + 1] == 0xA9 || (unsigned char)name[i + 1] == 0x89)) {
      words[w++] = 'e'; // é / É in "Pokémon"
      i++;
    } else if (isalnum(c))
      words[w++] = (char)tolower(c);
    else if (c == '.' && w && isdigit((unsigned char)words[w - 1]) && i + 1 < len && isdigit((unsigned char)name[i + 1]))
      words[w++] = '.'; // "1.2" stays one word
    else if (w && words[w - 1] != ' ')
      words[w++] = ' ';
  }
  words[w] = 0;
  size_t o = 0;
  if (n)
    out[0] = 0;
  char *next = words;
  for (char *word = pocket_strsep(&next, " "); word; word = pocket_strsep(&next, " ")) {
    if (!*word || !strcmp(word, "version"))
      continue;
    if (word[0] == 'v' && isdigit((unsigned char)word[1])) { // v1, v1.2.3
      bool version = true;
      for (char *c = word + 1; *c; c++)
        if (!isdigit((unsigned char)*c) && *c != '.')
          version = false;
      if (version)
        continue;
    }
    for (char *c = word; *c && o + 1 < n; c++)
      if (*c != '.')
        out[o++] = *c;
  }
  if (n)
    out[o < n ? o : n - 1] = 0;
}

static size_t stem_len(const char *name) {
  const char *dot = strrchr(name, '.');
  return dot && dot != name ? (size_t)(dot - name) : strlen(name);
}
static const char *leaf(const char *path) {
  const char *name = path;
  for (const char *s = path; *s; s++)
    if (*s == '/' || *s == '\\')
      name = s + 1;
  return name;
}

int si_name_score(const char *saveFile, const char *romFile) {
  const char *s = leaf(saveFile), *r = leaf(romFile);
  size_t sl = stem_len(s), rl = stem_len(r);
  // "Game.gba.sav" (DATA/saves' own naming) is the game's name too.
  if (sl > rl && s[rl] == '.' && !strncasecmp(s, r, rl) && !strncasecmp(s + rl, r + rl, sl - rl))
    return 3;
  if (sl == rl && !strncasecmp(s, r, sl))
    return 3;
  char a[256], b[256];
  si_name_key(s, a, sizeof a);
  si_name_key(r, b, sizeof b);
  return a[0] && !strcmp(a, b) ? 2 : 0;
}

static bool path_sep(char c) {
#ifdef _WIN32
  return c == '/' || c == '\\';
#else
  return c == '/';
#endif
}
/* How far A and B agree as paths (a run of separators one, and on Windows / as \ and case not counting): the ends
 * reached, in *A and *B. */
static void path_agree(const char **a, const char **b) {
  const char *x = *a, *y = *b;
  while (*x && *y) {
    if (path_sep(*x) && path_sep(*y)) {
      while (path_sep(x[1]))
        x++;
      while (path_sep(y[1]))
        y++;
    } else {
#ifdef _WIN32
      if (tolower((unsigned char)*x) != tolower((unsigned char)*y))
        break;
#else
      if (*x != *y)
        break;
#endif
    }
    x++, y++;
  }
  *a = x, *b = y;
}

bool si_same_path(const char *a, const char *b) {
  path_agree(&a, &b);
  return !*a && !*b;
}

bool si_is_own(const char *path, const char *dest, const char *old) {
  if (si_same_path(path, dest))
    return true;
  const char *p = path, *o = old;
  path_agree(&p, &o);
  if (*o) // PATH doesn't start with OLD
    return false;
#ifdef _WIN32
  return !*p || !strcasecmp(p, ".sav");
#else
  return !*p || !strcmp(p, ".sav");
#endif
}

/* --- places --- */
static int place(struct si_place *out, int count, int max, const char *dir, const char *label, int depth, bool n3ds) {
  if (count >= max || !dir || !*dir || !pocket_is_dir(dir))
    return count;
  for (int i = 0; i < count; i++)
    if (!strcmp(out[i].dir, dir))
      return count;
  snprintf(out[count].dir, sizeof out[count].dir, "%s", dir);
  snprintf(out[count].label, sizeof out[count].label, "%s", label);
  out[count].depth = depth;
  out[count].n3ds = n3ds;
  return count + 1;
}
static int place_in(struct si_place *out, int count, int max, const char *base, const char *rest, const char *label,
                    int depth, bool n3ds) {
  if (!base || !*base)
    return count;
  char dir[SI_PATH];
#ifdef _WIN32
  snprintf(dir, sizeof dir, "%s\\%s", base, rest);
  for (char *c = dir; *c; c++)
    if (*c == '/')
      *c = '\\';
#else
  snprintf(dir, sizeof dir, "%s/%s", base, rest);
#endif
  return place(out, count, max, dir, label, depth, n3ds);
}

int si_places(struct si_place *out, int max, const char *home, const char *appData, const char *localAppData) {
  int n = 0;
  (void)localAppData;
#ifdef _WIN32
  n = place_in(out, n, max, appData, "RetroArch/saves", "RETROARCH", 2, false);
  static const char *const installs[] = {"C:/RetroArch-Win64/saves", "C:/RetroArch/saves",
                                         "C:/Program Files/RetroArch/saves",
                                         "C:/Program Files (x86)/Steam/steamapps/common/RetroArch/saves",
                                         "D:/SteamLibrary/steamapps/common/RetroArch/saves",
                                         "D:/RetroArch-Win64/saves", "D:/RetroArch/saves"};
  for (size_t i = 0; i < sizeof installs / sizeof *installs; i++) {
    char dir[SI_PATH];
    snprintf(dir, sizeof dir, "%s", installs[i]);
    for (char *c = dir; *c; c++)
      if (*c == '/')
        *c = '\\';
    n = place(out, n, max, dir, "RETROARCH", 2, false);
  }
  n = place_in(out, n, max, home, "Emulation/saves", "EMUDECK", 3, false);
  n = place(out, n, max, "C:\\Emulation\\saves", "EMUDECK", 3, false);
  n = place(out, n, max, "D:\\Emulation\\saves", "EMUDECK", 3, false);
  n = place_in(out, n, max, appData, "Azahar", "AZAHAR", 0, true);
  n = place_in(out, n, max, appData, "AzaharPlus", "AZAHAR PLUS", 0, true);
  n = place_in(out, n, max, appData, "Lime3DS", "LIME3DS", 0, true);
  n = place_in(out, n, max, appData, "Citra", "CITRA", 0, true);
#else
  (void)appData;
  n = place_in(out, n, max, home, ".config/retroarch/saves", "RETROARCH", 2, false);
  n = place_in(out, n, max, home, ".var/app/org.libretro.RetroArch/config/retroarch/saves", "RETROARCH", 2, false);
  n = place_in(out, n, max, home, "snap/retroarch/current/.config/retroarch/saves", "RETROARCH", 2, false);
  n = place_in(out, n, max, home, "Emulation/saves", "EMUDECK", 3, false);
  n = place_in(out, n, max, home, ".local/share/azahar-emu", "AZAHAR", 0, true);
  n = place_in(out, n, max, home, ".var/app/org.azahar_emu.Azahar/data/azahar-emu", "AZAHAR", 0, true);
  n = place_in(out, n, max, home, ".local/share/lime3ds-emu", "LIME3DS", 0, true);
  n = place_in(out, n, max, home, ".local/share/citra-emu", "CITRA", 0, true);
  n = place_in(out, n, max, home, ".var/app/org.citra_emu.citra/data/citra-emu", "CITRA", 0, true);
#endif
  return n;
}

/* --- scanning --- */
struct names {
  char **v;
  int n, cap;
};
static void collect(const char *name, void *user) {
  struct names *l = user;
  if (l->n == l->cap) {
    int cap = l->cap ? l->cap * 2 : 32;
    char **v = realloc(l->v, sizeof *v * (size_t)cap);
    if (!v)
      return;
    l->v = v, l->cap = cap;
  }
  l->v[l->n] = strdup(name);
  if (l->v[l->n])
    l->n++;
}
static void names_free(struct names *l) {
  for (int i = 0; i < l->n; i++)
    free(l->v[i]);
  free(l->v);
}
static void join(char *out, size_t size, const char *dir, const char *name) {
  size_t l = strlen(dir);
  bool sep = l && (dir[l - 1] == '/' || dir[l - 1] == '\\');
#ifdef _WIN32
  const char *slash = sep ? "" : "\\";
#else
  const char *slash = sep ? "" : "/";
#endif
  if ((size_t)snprintf(out, size, "%s%s%s", dir, slash, name) >= size)
    out[0] = 0; // too long a path: nothing, rather than another one
}
static bool contains_ci(const char *hay, const char *needle) {
  size_t n = strlen(needle);
  for (const char *h = hay; *h; h++)
    if (!strncasecmp(h, needle, n))
      return true;
  return false;
}
/* The source a file's own name or folder says, over LABEL. */
static void label_for(const char *path, const char *label, char *out, size_t n) {
  const char *dot = strrchr(path, '.');
  if (dot && !strcasecmp(dot, ".dsv"))
    label = contains_ci(path, "drastic") ? "DRASTIC" : "DESMUME";
  else if (dot && !strcasecmp(dot, ".duc"))
    label = "ACTION REPLAY";
  else if (contains_ci(path, "retroarch") || (dot && !strcasecmp(dot, ".srm")))
    label = "RETROARCH";
  else if (contains_ci(path, "melonds"))
    label = "MELONDS";
  else if (contains_ci(path, "mgba"))
    label = "MGBA";
  else if (contains_ci(path, "drastic"))
    label = "DRASTIC";
  snprintf(out, n, "%s", label);
}
static bool skipped_folder(const char *name) {
  return !strcasecmp(name, "pokedaisy-backups") || !strcasecmp(name, "ropeaway-backups") ||
         !strcasecmp(name, "save-slots") || !strcasecmp(name, "backups") || name[0] == '.';
}

int si_scan(const char *dir, const char *label, int depth, struct si_found *out, int max, int count) {
  struct names l = {0};
  if (count >= max || !pocket_list_dir(dir, collect, &l)) {
    names_free(&l);
    return count;
  }
  char path[SI_PATH];
  for (int i = 0; i < l.n && count < max; i++) {
    join(path, sizeof path, dir, l.v[i]);
    if (pocket_is_dir(path)) {
      if (depth > 0 && !skipped_folder(l.v[i]))
        count = si_scan(path, label, depth - 1, out, max, count);
      continue;
    }
    if (!si_is_save_file(l.v[i]) || strstr(l.v[i], ".backup-") || strstr(l.v[i], ".before-"))
      continue;
    long long size = pocket_file_size(path);
    if (size < 16 || size > 40ll << 20) // a RetroArch-packed save can be a few hundred bytes
      continue;
    struct si_found *f = &out[count++];
    memset(f, 0, sizeof *f);
    snprintf(f->path, sizeof f->path, "%s", path);
    label_for(path, label, f->label, sizeof f->label);
    const char *dot = strrchr(l.v[i], '.');
    f->system = (dot && (!strcasecmp(dot, ".dsv") || !strcasecmp(dot, ".duc"))) || size > 131072 + 64 ? SI_NDS : SI_NONE;
    f->when = pocket_file_time(path);
    f->size = size;
  }
  names_free(&l);
  return count;
}

bool si_n3ds_title(const char *path, unsigned long long *titleId) {
  // The last five parts: title / <high> / <low> / data / <8 hex digits>
  const char *part[6];
  int found = 0;
  const char *end = path + strlen(path);
  while (end > path && (end[-1] == '/' || end[-1] == '\\'))
    end--;
  const char *s = end;
  size_t partLen[6];
  while (found < 5) {
    const char *e = s;
    while (s > path && s[-1] != '/' && s[-1] != '\\')
      s--;
    part[found] = s;
    partLen[found] = (size_t)(e - s);
    found++;
    if (s <= path)
      break;
    s--; // over the separator
  }
  if (found < 5 || partLen[0] != 8 || partLen[1] != 4 || strncasecmp(part[1], "data", 4) || partLen[2] != 8 ||
      partLen[3] != 8 || partLen[4] != 5 || strncasecmp(part[4], "title", 5))
    return false;
  unsigned long long id = 0;
  for (int k = 3; k >= 2; k--)
    for (size_t i = 0; i < 8; i++) {
      char c = (char)tolower((unsigned char)part[k][i]);
      if (!isxdigit((unsigned char)c))
        return false;
      id = id << 4 | (unsigned long long)(isdigit((unsigned char)c) ? c - '0' : c - 'a' + 10);
    }
  *titleId = id;
  return true;
}

/* The newest change of any file in DIR (one level of folders down), and their total size. */
static void folder_stats(const char *dir, long long *when, long long *size, int depth) {
  struct names l = {0};
  pocket_list_dir(dir, collect, &l);
  char path[SI_PATH];
  for (int i = 0; i < l.n; i++) {
    join(path, sizeof path, dir, l.v[i]);
    if (pocket_is_dir(path)) {
      if (depth > 0)
        folder_stats(path, when, size, depth - 1);
      continue;
    }
    long long t = pocket_file_time(path), s = pocket_file_size(path);
    if (t > *when)
      *when = t;
    if (s > 0)
      *size += s;
  }
  names_free(&l);
}

/* Under an sdmc folder: Nintendo 3DS/<id0>/<id1>/title/<high>/<low>/data/00000001 for every title. */
static int scan_sdmc(const char *sdmc, const char *label, struct si_found *out, int max, int count) {
  char n3ds[SI_PATH];
  join(n3ds, sizeof n3ds, sdmc, "Nintendo 3DS");
  struct names id0 = {0};
  pocket_list_dir(n3ds, collect, &id0);
  for (int a = 0; a < id0.n && count < max; a++) {
    char p0[SI_PATH];
    join(p0, sizeof p0, n3ds, id0.v[a]);
    struct names id1 = {0};
    pocket_list_dir(p0, collect, &id1);
    for (int b = 0; b < id1.n && count < max; b++) {
      char title[SI_PATH], p1[SI_PATH];
      join(p1, sizeof p1, p0, id1.v[b]);
      join(title, sizeof title, p1, "title");
      struct names highs = {0};
      pocket_list_dir(title, collect, &highs);
      for (int h = 0; h < highs.n && count < max; h++) {
        if (strlen(highs.v[h]) != 8)
          continue;
        char ph[SI_PATH];
        join(ph, sizeof ph, title, highs.v[h]);
        struct names lows = {0};
        pocket_list_dir(ph, collect, &lows);
        for (int o = 0; o < lows.n && count < max; o++) {
          char save[SI_PATH], tmp[SI_PATH];
          join(tmp, sizeof tmp, ph, lows.v[o]);
          join(save, sizeof save, tmp, "data");
          join(tmp, sizeof tmp, save, "00000001");
          unsigned long long id;
          if (!pocket_is_dir(tmp) || !si_n3ds_title(tmp, &id))
            continue;
          long long when = 0, size = 0;
          folder_stats(tmp, &when, &size, 3);
          if (size <= 0)
            continue; // a folder with no save in it
          struct si_found *f = &out[count++];
          memset(f, 0, sizeof *f);
          snprintf(f->path, sizeof f->path, "%s", tmp);
          snprintf(f->label, sizeof f->label, "%s", label);
          f->system = SI_N3DS;
          f->when = when;
          f->size = size;
          f->titleId = id;
        }
        names_free(&lows);
      }
      names_free(&highs);
    }
    names_free(&id1);
  }
  names_free(&id0);
  return count;
}

int si_scan_n3ds(const char *dir, const char *label, int depth, struct si_found *out, int max, int count) {
  char probe[SI_PATH];
  join(probe, sizeof probe, dir, "Nintendo 3DS");
  if (pocket_is_dir(probe))
    return scan_sdmc(dir, label, out, max, count);
  join(probe, sizeof probe, dir, "sdmc");
  if (pocket_is_dir(probe))
    return si_scan_n3ds(probe, label, 0, out, max, count);
  if (depth <= 0)
    return count;
  struct names l = {0};
  pocket_list_dir(dir, collect, &l);
  for (int i = 0; i < l.n && count < max; i++) {
    char path[SI_PATH];
    join(path, sizeof path, dir, l.v[i]);
    if (!skipped_folder(l.v[i]) && strcasecmp(l.v[i], "n3ds") && pocket_is_dir(path))
      count = si_scan_n3ds(path, label, depth - 1, out, max, count);
  }
  names_free(&l);
  return count;
}
