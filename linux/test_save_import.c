/* IMPORT SAVES (save_import.h): other emulators' wrappers taken off, sizes fixed, names matched, folders scanned. */
#include "pocket_os.h"
#include "save_import.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static unsigned char *pattern(size_t n) {
  unsigned char *p = malloc(n);
  assert(p);
  for (size_t i = 0; i < n; i++)
    p[i] = (unsigned char)(i * 7 + 3);
  return p;
}
static void put32(unsigned char *p, uint32_t v) {
  p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24);
}
static void put_file(const char *path, const unsigned char *data, size_t n) {
  FILE *f = fopen(path, "wb");
  assert(f);
  assert(fwrite(data, 1, n, f) == n);
  fclose(f);
}
static void join(char *out, size_t n, const char *a, const char *b) { snprintf(out, n, "%s/%s", a, b); }

static void plain_and_sizes(void) {
  unsigned char *save = pattern(131072 + 16), *out;
  size_t n;
  char fixed[200];
  // A plain 128 KB save, and one with mGBA's clock after it: both as they are.
  assert(si_convert(SI_GBA, save, 131072, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 131072 && !memcmp(out, save, n) && !fixed[0]);
  free(out);
  assert(si_convert(SI_GBA, save, 131072 + 16, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 131072 + 16 && !fixed[0]);
  free(out);
  // A few bytes too many (an emulator's own after the save): dropped.
  assert(si_convert(SI_GBA, save, 65536 + 40, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 65536 && !memcmp(out, save, n) && strstr(fixed, "extra bytes"));
  free(out);
  // Too short: filled out to the chip with 0xFF.
  assert(si_convert(SI_GBA, save, 20000, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 32768 && !memcmp(out, save, 20000) && out[20000] == 0xFF && out[32767] == 0xFF && strstr(fixed, "32 KB"));
  free(out);
  // Too big, too small, empty.
  unsigned char *big = pattern(300000);
  assert(si_convert(SI_GBA, big, 300000, 0, &out, &n, fixed, sizeof fixed) == SI_TOO_BIG && !out);
  assert(si_convert(SI_GBA, save, 100, 0, &out, &n, fixed, sizeof fixed) == SI_TOO_SMALL);
  unsigned char blank[8192];
  memset(blank, 0xFF, sizeof blank);
  assert(si_convert(SI_GBA, blank, sizeof blank, 0, &out, &n, fixed, sizeof fixed) == SI_EMPTY);
  // A Game Boy save with VBA's 48-byte clock keeps it.
  assert(si_convert(SI_GB, save, 32768 + 48, 0, &out, &n, fixed, sizeof fixed) == SI_OK && n == 32768 + 48 && !fixed[0]);
  free(out);
  // A DS save must be the cart's size: filled out to it, or cut when the rest is blank, else refused.
  assert(si_convert(SI_NDS, big, 262144, 524288, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 524288 && !memcmp(out, big, 262144) && out[300000] == 0xFF && strstr(fixed, "512 KB"));
  free(out);
  unsigned char *padded = malloc(524288);
  memcpy(padded, big, 262144);
  memset(padded + 262144, 0xFF, 262144);
  assert(si_convert(SI_NDS, padded, 524288, 262144, &out, &n, fixed, sizeof fixed) == SI_OK && n == 262144);
  free(out);
  memcpy(padded, big, 300000);
  assert(si_convert(SI_NDS, padded, 524288, 262144, &out, &n, fixed, sizeof fixed) == SI_WRONG_SIZE);
  free(padded);
  free(big);
  free(save);
}

/* Boundless Black 2 (IMWE): its cart has 1 MB in melonDS, so a 512 KB save from another emulator is filled out to that
 * with erased flash, even over a 512 KB save the game has; other DS games keep their save's size. */
static void boundless(void) {
  unsigned char head[16] = {0}, other[16] = {0};
  memcpy(head, "POKEMON B2", 10), memcpy(head + 12, "IMWE", 4);
  memcpy(other, head, 12), memcpy(other + 12, "IREO", 4);
  assert(si_nds_cart_save_size(head, sizeof head) == 1048576);
  assert(!si_nds_cart_save_size(other, sizeof other) && !si_nds_cart_save_size(head, 12));
  unsigned char *half = pattern(524288), *out;
  size_t n;
  char fixed[200];
  assert(si_convert_cart(half, 524288, 1048576, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 1048576 && !memcmp(out, half, 524288) && out[524288] == 0xFF && out[1048575] == 0xFF);
  assert(strstr(fixed, "filled out to 1 MB") && !strstr(fixed, "like your save"));
  free(out);
  // Already 1 MB: as it is. Bigger with a blank tail: cut. Bigger with data there: refused.
  unsigned char *whole = malloc(2097152);
  assert(whole);
  memcpy(whole, half, 524288);
  memset(whole + 524288, 0xFF, 2097152 - 524288);
  assert(si_convert_cart(whole, 1048576, 1048576, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 1048576 && !memcmp(out, whole, n) && !fixed[0]);
  free(out);
  assert(si_convert_cart(whole, 2097152, 1048576, &out, &n, fixed, sizeof fixed) == SI_OK && n == 1048576);
  free(out);
  whole[1500000] = 1;
  assert(si_convert_cart(whole, 2097152, 1048576, &out, &n, fixed, sizeof fixed) == SI_WRONG_SIZE && !out);
  // An empty one is still refused.
  memset(whole, 0xFF, 524288);
  assert(si_convert_cart(whole, 524288, 1048576, &out, &n, fixed, sizeof fixed) == SI_EMPTY && !out);
  free(whole);
  free(half);
}

static void wrappers(void) {
  unsigned char *save = pattern(524288), *out;
  size_t n;
  char fixed[200];
  // DeSmuME's .dsv: the save, then its 122-byte footer.
  static const char snip[] = "|<--Snip above here to create a raw sav by excluding this DeSmuME savedata footer:";
  size_t dn = 524288 + (sizeof snip - 1) + 24 + 16;
  unsigned char *dsv = malloc(dn);
  memcpy(dsv, save, 524288);
  memcpy(dsv + 524288, snip, sizeof snip - 1);
  unsigned char *q = dsv + 524288 + sizeof snip - 1;
  put32(q, 524288), put32(q + 4, 524288), put32(q + 8, 2), put32(q + 12, 3), put32(q + 16, 524288), put32(q + 20, 0);
  memcpy(q + 24, "|-DESMUME SAVE-|", 16);
  assert(dn == 524288 + 122);
  assert(si_convert(SI_NDS, dsv, dn, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 524288 && !memcmp(out, save, n) && strstr(fixed, "DeSmuME"));
  free(out);
  free(dsv);
  // An Action Replay .duc: 0xA4 bytes of header.
  unsigned char *duc = calloc(1, 0xA4 + 65536);
  memcpy(duc, "ARDS000000000001", 16);
  memcpy(duc + 0xA4, save, 65536);
  assert(si_convert(SI_NDS, duc, 0xA4 + 65536, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 65536 && !memcmp(out, save, n) && strstr(fixed, "Action Replay"));
  free(out);
  free(duc);
  // NO$GBA, plain and packed.
  unsigned char *nc = calloc(1, 0x4C + 32768);
  memcpy(nc, "NocashGbaBackupMediaSavDataFile\x1A", 32);
  memcpy(nc + 0x40, "SRAM", 4);
  put32(nc + 0x44, 0), put32(nc + 0x48, 32768);
  memcpy(nc + 0x4C, save, 32768);
  assert(si_convert(SI_GBA, nc, 0x4C + 32768, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 32768 && !memcmp(out, save, n) && strstr(fixed, "NO$GBA"));
  free(out);
  // Packed: 3 bytes as they are, 8000h - 3 copies of 0x55 (80h, byte, u16), 40 more 0x55 (81h..), the end.
  unsigned char packed[0x50 + 16] = {0};
  memcpy(packed, nc, 0x48);
  put32(packed + 0x44, 1), put32(packed + 0x48, 12), put32(packed + 0x4C, 32768 + 40);
  unsigned char *r = packed + 0x50;
  r[0] = 3, r[1] = 1, r[2] = 2, r[3] = 3;
  r[4] = 0x80, r[5] = 0x55, r[6] = (unsigned char)(32765 & 0xFF), r[7] = (unsigned char)(32765 >> 8);
  r[8] = 0x80 + 40, r[9] = 0x55, r[10] = 0;
  assert(si_convert(SI_GBA, packed, sizeof packed, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == 32768 && out[0] == 1 && out[2] == 3 && out[3] == 0x55 && out[32767] == 0x55 && strstr(fixed, "extra"));
  free(out);
  free(nc);
  // RetroArch's RZIP (version 1, zlib chunks of 64 KB).
  size_t total = 131072;
  unsigned char *rz = malloc(20 + 2 * (4 + compressBound(65536)));
  memcpy(rz, "#RZIPv\x01#", 8);
  put32(rz + 8, 65536), put32(rz + 12, (uint32_t)total), put32(rz + 16, 0);
  size_t p = 20;
  for (int c = 0; c < 2; c++) {
    uLongf len = compressBound(65536);
    assert(compress(rz + p + 4, &len, save + c * 65536, 65536) == Z_OK);
    put32(rz + p, (uint32_t)len);
    p += 4 + len;
  }
  assert(si_convert(SI_GBA, rz, p, 0, &out, &n, fixed, sizeof fixed) == SI_OK);
  assert(n == total && !memcmp(out, save, n) && strstr(fixed, "RetroArch"));
  free(out);
  rz[6] = 2; // Zstandard: not readable here
  assert(si_convert(SI_GBA, rz, p, 0, &out, &n, fixed, sizeof fixed) == SI_UNREADABLE);
  free(rz);
  free(save);
}

static void names(void) {
  char k[256];
  si_name_key("C:\\Saves\\Pokemon - Emerald Version (USA, Europe).srm", k, sizeof k);
  assert(!strcmp(k, "pokemonemerald"));
  si_name_key("pokemon emerald.sav", k, sizeof k);
  assert(!strcmp(k, "pokemonemerald"));
  si_name_key("Pok\xc3\xa9mon Unbound v2.1.1.1.gba", k, sizeof k);
  assert(!strcmp(k, "pokemonunbound"));
  si_name_key("Radical Red 4.1 [hack].sav", k, sizeof k);
  assert(!strcmp(k, "radicalred41"));
  assert(si_name_score("/x/Pokemon - Emerald.srm", "/roms/Pokemon - Emerald.gba") == 3);
  assert(si_name_score("/x/Pokemon - Emerald.gba.sav", "/roms/Pokemon - Emerald.gba") == 3);
  assert(si_name_score("/x/pokemon emerald.sav", "/roms/Pokemon - Emerald Version (USA).gba") == 2);
  assert(si_name_score("/x/Pokemon - Ruby.sav", "/roms/Pokemon - Emerald.gba") == 0);
  assert(si_system_of("a.GBA") == SI_GBA && si_system_of("b.gbc") == SI_GB && si_system_of("c.nds") == SI_NDS &&
         si_system_of("d.3ds") == SI_N3DS && si_system_of("e.txt") == SI_NONE);
  assert(si_is_save_file("x.SRM") && si_is_save_file("x.dsv") && !si_is_save_file("x.ss1") && !si_is_save_file(".sav"));
  unsigned long long id;
  assert(si_n3ds_title("/u/sdmc/Nintendo 3DS/0/0/title/00040000/0011c400/data/00000001", &id) && id == 0x000400000011c400ull);
  assert(!si_n3ds_title("/u/sdmc/Nintendo 3DS/0/0/title/00040000/0011c400/data", &id));
}

static void scanning(void) {
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/save-import-XXXXXX", pocket_temp_root());
  char *root = pocket_mkdtemp(tmpl);
  assert(root);
  char dir[1200], sub[1300], path[1400];
  unsigned char *save = pattern(131072);
  join(dir, sizeof dir, root, "saves");
  pocket_mkdir(dir);
  join(sub, sizeof sub, dir, "mGBA");
  pocket_mkdir(sub);
  join(path, sizeof path, sub, "Pokemon - Emerald.srm");
  put_file(path, save, 131072);
  join(path, sizeof path, dir, "Pokemon - Platinum.dsv");
  put_file(path, save, 131072);
  join(path, sizeof path, dir, "Pokemon - Emerald.ss1"); // a state: not a save
  put_file(path, save, 131072);
  join(sub, sizeof sub, dir, "pokedaisy-backups"); // this app's own copies
  pocket_mkdir(sub);
  join(path, sizeof path, sub, "Pokemon - Emerald.sav");
  put_file(path, save, 131072);
  struct si_found found[16];
  int n = si_scan(dir, "SOMEWHERE", 2, found, 16, 0);
  assert(n == 2);
  bool sawSrm = false, sawDsv = false;
  for (int i = 0; i < n; i++) {
    if (strstr(found[i].path, "Emerald.srm"))
      sawSrm = !strcmp(found[i].label, "RETROARCH") && found[i].system == SI_NONE && found[i].size == 131072;
    if (strstr(found[i].path, "Platinum.dsv"))
      sawDsv = !strcmp(found[i].label, "DESMUME") && found[i].system == SI_NDS;
  }
  assert(sawSrm && sawDsv);
  // A 3DS emulator's user folder: sdmc/Nintendo 3DS/<id0>/<id1>/title/00040000/<low>/data/00000001/main.
  char az[1200], p3[1400];
  join(az, sizeof az, root, "AzaharPlus");
  pocket_mkdir(az);
  const char *parts[] = {"sdmc", "Nintendo 3DS", "00000000000000000000000000000000", "00000000000000000000000000000000",
                         "title", "00040000", "001b5100", "data", "00000001"};
  snprintf(p3, sizeof p3, "%s", az);
  for (size_t i = 0; i < sizeof parts / sizeof *parts; i++) {
    strncat(p3, "/", sizeof p3 - strlen(p3) - 1);
    strncat(p3, parts[i], sizeof p3 - strlen(p3) - 1);
    pocket_mkdir(p3);
  }
  join(path, sizeof path, p3, "main");
  put_file(path, save, 4096);
  n = si_scan_n3ds(root, "AZAHAR PLUS", 2, found, 16, 0);
  assert(n == 1 && found[0].system == SI_N3DS && found[0].titleId == 0x00040000001b5100ull && found[0].size == 4096);
  struct si_place places[8];
  assert(si_places(places, 8, root, root, root) >= 0);
  free(save);
}

/* A save IMPORT SAVES finds beside the game is the game's own when it is the save the game reads, however its path is
 * spelled: the scan joins folders with \ on Windows, the game list with /. */
static void own_saves(void) {
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/save-own-XXXXXX", pocket_temp_root());
  char *root = pocket_mkdtemp(tmpl);
  assert(root);
  char roms[1200], dest[1300], path[1400], old[1300];
  join(roms, sizeof roms, root, "roms");
  pocket_mkdir(roms);
  unsigned char *save = pattern(131072);
  join(path, sizeof path, roms, "Pokemon - Emerald.gba");
  put_file(path, save, 16);
  join(dest, sizeof dest, roms, "Pokemon - Emerald.sav"); // the save the game reads, beside it
  put_file(dest, save, 131072);
  join(old, sizeof old, root, "saves/Pokemon - Emerald.gba");
  struct si_found found[4];
  int n = si_scan(roms, "GAME FOLDER", 1, found, 4, 0);
  assert(n == 1);
  assert(si_is_own(found[0].path, dest, old)); // the game's own save: not another emulator's
  assert(si_is_own(dest, dest, old));
  assert(si_is_own(old, dest, old));
  snprintf(path, sizeof path, "%s.sav", old);
  assert(si_is_own(path, dest, old));
  join(path, sizeof path, roms, "Pokemon - Emerald.srm"); // RetroArch's, beside the game: another emulator's
  assert(!si_is_own(path, dest, old));
  snprintf(path, sizeof path, "%s.srm", old);
  assert(!si_is_own(path, dest, old));
  assert(!si_is_own("/a/Game.sav", "/a/Game.sav.bak", "/x/saves/Game.gba"));

  assert(si_same_path("/a/b/Game.sav", "/a/b/Game.sav"));
  assert(si_same_path("/a//b/Game.sav", "/a/b/Game.sav"));
  assert(!si_same_path("/a/b/Game.sav", "/a/b/Game.sa"));
  assert(!si_same_path("/a/b/Game.sav", "/a/bb/Game.sav"));
#ifdef _WIN32
  assert(si_same_path("C:/Games/roms\\Game.sav", "C:\\Games\\roms/Game.sav"));
  assert(si_same_path("c:\\games\\ROMS\\game.SAV", "C:/Games/roms/Game.sav"));
  assert(si_is_own("D:\\pd\\roms\\Game.sav", "D:/pd/roms/Game.sav", "D:/pd/saves/Game.gba"));
  assert(si_is_own("d:\\PD\\saves\\game.gba.sav", "D:/pd/roms/Game.sav", "D:/pd/saves/Game.gba"));
  assert(!si_is_own("D:\\pd\\saves\\Game.gba.srm", "D:/pd/roms/Game.sav", "D:/pd/saves/Game.gba"));
#else
  // Elsewhere \ is part of a name and case counts: these are other files.
  assert(!si_same_path("/a/b\\Game.sav", "/a/b/Game.sav"));
  assert(!si_same_path("/a/b/game.sav", "/a/b/Game.sav"));
  assert(!si_is_own("/pd/roms/game.sav", "/pd/roms/Game.sav", "/pd/saves/Game.gba"));
#endif
  free(save);
}

int main(void) {
  plain_and_sizes();
  boundless();
  wrappers();
  names();
  scanning();
  own_saves();
  puts("save import: ok");
  return 0;
}
