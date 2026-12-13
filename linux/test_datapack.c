// SPDX-License-Identifier: GPL-3.0-or-later
// DATA PACKS (pd_pack.c, pd_ed25519.c, pd_game.c's hook, datapack.c): the format read line by line, entries this app
// can't read left out whole, versions compared, Ed25519 against RFC 8032's vectors, a pack kept only when signed and
// newer, an unknown ROM read with a pack's config (and a built-in ROM never), and the repository's datapacks/pack.txt.
#include "datapack.h"
#include "pd_ed25519.h"
#include "pd_game.h"
#include "pd_pack.h"
#include "pd_sha1.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A key for tests only: Ed25519 from the seed 32 x 0x42. The fixtures below were signed with it.
static const char* const TEST_KEY = "2152f8d19b791d24453242e15f2eab6cb7cffa7b6a5ed30097960e069881db12";
static const char* const PACK_A = "ropeaway-datapack 1\nserial 100\nrom 0123456789abcdef0123456789abcdef01234567\n"
                                  "title Test Hack 1.0\nengine emerald\nconfig emerald_retail\n";
static const char* const SIG_A = "6a1e306d22f9942af84e8ac5494323ada8c2983813b489e756b05b8904f2dc43ac2288559001f19e72979b99"
                                 "5051745cb0e32dc55eadc49d8cc05bb1396ae70d";
static const char* const PACK_B = "ropeaway-datapack 1\nserial 200\n";
static const char* const SIG_B = "80cdb509e2b3210464978eb7f57275b46b69718bc6e369295d0070a159139c8da36d04fffb9aa963fed9411d"
                                 "14558cb691cd5cde04a46747306c7cbb8c6a470a";
static const char* const PACK_C = "ropeaway-datapack 1\nserial 50\n";
static const char* const SIG_C = "06f96c04f1fb271e9d76893b25b2dcf643fb92d915b1e2a8cc21d387ffe5443225193e6db6f295d9b27148"
                                 "130eb7fd2ba269c13e1746eeae7971c54d15180508";

static void unhex(const char* s, uint8_t* out, size_t n) {
  for (size_t i = 0; i < n; i++) {
    unsigned v;
    assert(sscanf(s + 2 * i, "%2x", &v) == 1);
    out[i] = (uint8_t)v;
  }
}

static void rfc8032(void) {
  // RFC 8032 7.1, TEST 1 (empty message) and TEST 2 (one byte).
  uint8_t pk[32], sig[64], m = 0x72;
  unhex("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a", pk, 32);
  unhex("e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bb"
        "e24655141438e7a100b", sig, 64);
  assert(pd_ed25519_verify(sig, NULL, 0, pk));
  sig[10] ^= 1;
  assert(!pd_ed25519_verify(sig, NULL, 0, pk));
  unhex("3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c", pk, 32);
  unhex("92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11d8c387b2eaeb43"
        "02aeeb00d291612bb0c00", sig, 64);
  assert(pd_ed25519_verify(sig, &m, 1, pk));
  m = 0x73;
  assert(!pd_ed25519_verify(sig, &m, 1, pk));
  // SHA-512 of "abc" (FIPS 180-2).
  uint8_t h[64], want[64];
  pd_sha512((const uint8_t*)"abc", 3, h);
  unhex("ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce"
        "80e2a9ac94fa54ca49f", want, 64);
  assert(!memcmp(h, want, 64));
}

static void versions(void) {
  assert(pd_pack_version_cmp("0.4.8", "0.4.9") < 0);
  assert(pd_pack_version_cmp("0.10.0", "0.9.9") > 0);
  assert(pd_pack_version_cmp("1.0", "1.0.0") == 0);
  assert(pd_pack_version_cmp("dev", "9.9.9") > 0);
  assert(pd_pack_version_cmp("", "0.1.0") > 0);
  assert(pd_pack_version_cmp("0.5.0", "dev") < 0);
}

static void parse(void) {
  struct pd_pack p;
  const char* text = "# a comment\n"
                     "ropeaway-datapack 1\r\n"
                     "serial 1765650000\n"
                     "later-key whatever\n"
                     "\n"
                     "rom 1111111111111111111111111111111111111111\n"
                     "  title Good Hack 2.0\n"
                     "  engine firered\n"
                     "  config firered_rev0\n"
                     "  set playerParty 0x02024284\n"
                     "  set battlersCount -1\n"
                     "  verified yes\n"
                     "  android-kind GLAZED\n"
                     "rom 2222222222222222222222222222222222222222\n" // an engine this app doesn't know: left out
                     "  title Odd\n  engine crystal\n  config gb_crystal\n"
                     "rom 3333333333333333333333333333333333333333\n" // no config: left out
                     "  title No config\n  engine emerald\n"
                     "rom 4444444444444444444444444444444444444444\n" // a later app's
                     "  title Later\n  engine emerald\n  config emerald_retail\n  needs 9.0.0\n"
                     "rom 1111111111111111111111111111111111111111\n" // the same ROM again: the first wins
                     "  title Twice\n  engine emerald\n  config emerald_retail\n"
                     "rom NOTAHASH\n  title Bad\n  engine emerald\n  config emerald_retail\n";
  assert(pd_pack_parse(text, strlen(text), &p));
  assert(p.serial == 1765650000LL && p.romCount == 2 && p.skipped == 4);
  const struct pd_pack_rom* r = pd_pack_find(&p, "1111111111111111111111111111111111111111", "0.4.9");
  assert(r && !strcmp(r->title, "Good Hack 2.0") && r->engine == PD_GAME_FIRERED && r->verified);
  assert(r->setCount == 2 && r->sets[0].value == 0x02024284 && r->sets[1].value == -1);
  assert(pd_pack_find(&p, "4444444444444444444444444444444444444444", "0.4.9") == NULL);
  assert(pd_pack_find(&p, "4444444444444444444444444444444444444444", "9.0.0") != NULL);
  assert(pd_pack_find(&p, "4444444444444444444444444444444444444444", "dev") != NULL);
  pd_pack_free(&p);

  // Not a pack, another format, or no serial: refused whole.
  assert(!pd_pack_parse("v1\nweek 2026-11-30\n", 18, &p));
  assert(!pd_pack_parse("ropeaway-datapack 2\nserial 5\n", 29, &p));
  assert(!pd_pack_parse("ropeaway-datapack 1\n", 20, &p));
  // A whole pack for a later app: found by nothing here.
  const char* later = "ropeaway-datapack 1\nserial 9\nneeds 99.0\nrom 1111111111111111111111111111111111111111\n"
                      "title X\nengine emerald\nconfig emerald_retail\n";
  assert(pd_pack_parse(later, strlen(later), &p));
  assert(!pd_pack_find(&p, "1111111111111111111111111111111111111111", "0.4.9"));
  pd_pack_free(&p);
}

static void signatures(void) {
  uint8_t key[32];
  unhex(TEST_KEY, key, 32);
  assert(pd_pack_signed(PACK_A, strlen(PACK_A), SIG_A, strlen(SIG_A), key));
  char sigNl[200];
  snprintf(sigNl, sizeof sigNl, "%s\n", SIG_A); // a trailing newline is fine
  assert(pd_pack_signed(PACK_A, strlen(PACK_A), sigNl, strlen(sigNl), key));
  assert(!pd_pack_signed(PACK_A, strlen(PACK_A) - 1, SIG_A, strlen(SIG_A), key)); // one byte less
  assert(!pd_pack_signed(PACK_B, strlen(PACK_B), SIG_A, strlen(SIG_A), key));     // another pack's signature
  assert(!pd_pack_signed(PACK_A, strlen(PACK_A), "00", 2, key));
}

static void keep(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/pd-datapack-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(dir));
  uint8_t key[32];
  unhex(TEST_KEY, key, 32);
  assert(datapack_keep(dir, PACK_A, strlen(PACK_A), SIG_A, strlen(SIG_A), key) == DATAPACK_KEPT);
  assert(datapack_keep(dir, PACK_A, strlen(PACK_A), SIG_A, strlen(SIG_A), key) == DATAPACK_SAME);
  assert(datapack_keep(dir, PACK_C, strlen(PACK_C), SIG_C, strlen(SIG_C), key) == DATAPACK_SAME); // older: refused
  assert(datapack_keep(dir, PACK_B, strlen(PACK_B), SIG_A, strlen(SIG_A), key) == DATAPACK_UNSIGNED);
  // Loaded with the test key (the env var stands in for the built-in key).
  pocket_setenv("POCKET_DATAPACK_KEY", TEST_KEY);
  datapack_load(dir, true, "0.4.9");
  assert(datapack_serial() == 100 && datapack_games() == 1 && pd_pack_active);
  datapack_load(dir, false, "0.4.9"); // DATA PACKS OFF: none
  assert(!pd_pack_active && datapack_serial() == 0);
  assert(datapack_keep(dir, PACK_B, strlen(PACK_B), SIG_B, strlen(SIG_B), key) == DATAPACK_KEPT); // newer
  datapack_load(dir, true, "0.4.9");
  assert(datapack_serial() == 200 && datapack_games() == 0);
  // A pack edited on disk afterwards no longer reads.
  char path[1100];
  snprintf(path, sizeof path, "%s/datapacks/pack.txt", dir);
  FILE* f = fopen(path, "ab");
  fputs("rom 1234\n", f);
  fclose(f);
  datapack_load(dir, true, "0.4.9");
  assert(!pd_pack_active);
  datapack_load(dir, false, NULL);
  const char* files[] = {"datapacks/pack.txt", "datapacks/pack.sig", "datapacks"};
  for (int i = 0; i < 3; i++) {
    snprintf(path, sizeof path, "%s/%s", dir, files[i]);
    if (i < 2) remove(path);
    else pocket_rmdir(path);
  }
  pocket_rmdir(dir);
}

static uint8_t rom[0x100000];

static void identify(void) {
  memcpy(rom + 0xA0, "POKEMON EMER", 12);
  memcpy(rom + 0xAC, "BPEE", 4);
  rom[0xB2] = 0x96;
  for (size_t i = 0x200; i < sizeof rom; i++) rom[i] = (uint8_t)(i * 7 + 3);
  struct pd_sha1 s;
  char sha1[41];
  pd_sha1_init(&s);
  pd_sha1_update(&s, rom, sizeof rom);
  pd_sha1_hex(&s, sha1);

  struct pd_game g;
  memset(&g, 0, sizeof g);
  pd_game_detect(&g, rom, sizeof rom);
  g.rom = rom;
  g.romSize = sizeof rom;
  pd_game_identify_quiet(&g);
  assert(!g.fromPack && g.unsupported); // nothing knows it

  char text[600];
  snprintf(text, sizeof text,
           "ropeaway-datapack 1\nserial 7\nrom %s\ntitle Pokemon Test Emerald 1.0\nengine emerald\n"
           "config emerald_retail\nset playerParty 0x02024300\nset moveMask 0xFFFF\n"
           "rom 7c5ed3b3ce796ef2ef05878b31836b090dc7b7b5\ntitle Not FireRed\nengine emerald\nconfig emerald_retail\n",
           sha1);
  struct pd_pack p;
  assert(pd_pack_parse(text, strlen(text), &p));
  pd_pack_active = &p;
  pd_pack_app_version = "0.4.9";
  memset(&g, 0, sizeof g);
  pd_game_detect(&g, rom, sizeof rom);
  g.rom = rom;
  g.romSize = sizeof rom;
  pd_game_identify_quiet(&g);
  assert(g.fromPack && !g.unsupported && g.cfg && g.kind == PD_GAME_EMERALD);
  assert(!strcmp(g.title, "Pokemon Test Emerald 1.0"));
  assert(g.cfg->playerParty == 0x02024300 && g.cfg->moveMask == 0xFFFF);
  const struct pd_config* first = g.cfg;
  pd_game_identify_quiet(&g); // the same copy again: nothing rebuilt
  assert(g.cfg == first);

  // A field this app lacks, or a config it lacks: the entry is left out whole and the ROM stays unknown.
  snprintf(text, sizeof text,
           "ropeaway-datapack 1\nserial 8\nrom %s\ntitle X\nengine emerald\nconfig emerald_retail\nset noSuchField 1\n", sha1);
  struct pd_pack q;
  assert(pd_pack_parse(text, strlen(text), &q));
  pd_pack_active = &q;
  pd_game_identify_quiet(&g);
  assert(!g.fromPack && g.unsupported);
  pd_pack_free(&q);
  snprintf(text, sizeof text, "ropeaway-datapack 1\nserial 9\nrom %s\ntitle X\nengine emerald\nconfig no_such_config\n", sha1);
  assert(pd_pack_parse(text, strlen(text), &q));
  pd_pack_active = &q;
  pd_game_identify_quiet(&g);
  assert(!g.fromPack && g.unsupported);
  pd_pack_free(&q);
  pd_pack_active = NULL;
  pd_pack_free(&p);
}

// The repository's own pack source reads (the signer adds the serial: here one stands in for it).
static void repo_pack(void) {
  char path[1024];
  snprintf(path, sizeof path, "%s", __FILE__);
  char* slash = strrchr(path, '/');
  assert(slash);
  *slash = 0;
  slash = strrchr(path, '/');
  assert(slash);
  snprintf(slash, sizeof path - (size_t)(slash - path), "/datapacks/pack.txt");
  FILE* f = fopen(path, "rb");
  assert(f);
  static char body[PD_PACK_FILE_MAX];
  size_t n = fread(body, 1, sizeof body - 64, f);
  fclose(f);
  body[n] = 0;
  char* nl = strchr(body, '\n');
  assert(nl && !strncmp(body, "ropeaway-datapack 1", 19));
  static char withSerial[PD_PACK_FILE_MAX];
  int head = (int)(nl - body + 1);
  snprintf(withSerial, sizeof withSerial, "%.*sserial 1\n%s", head, body, nl + 1);
  struct pd_pack p;
  assert(pd_pack_parse(withSerial, strlen(withSerial), &p));
  assert(p.skipped == 0);
  for (int i = 0; i < p.romCount; i++) assert(pd_game_pack_config(&p, &p.roms[i])); // every entry reads here
  pd_pack_free(&p);
}

int main(void) {
  rfc8032();
  versions();
  parse();
  signatures();
  keep();
  identify();
  repo_pack();
  puts("datapack: ok");
  return 0;
}
