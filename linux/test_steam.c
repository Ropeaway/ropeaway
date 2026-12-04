/* GPL-3.0, see ../NOTICE. steam: ADD TO STEAM's shortcuts.vdf (read, kept whole, written back), shortcut ids, the
 * grid art, and loginusers.vdf's most recent account. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"
#include "steam.h"

static unsigned char *slurp(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *d = malloc((size_t)n + 1);
  *len = fread(d, 1, (size_t)n, f);
  fclose(f);
  return d;
}
static void spit(const char *path, const void *d, size_t len) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fwrite(d, 1, len, f);
  fclose(f);
}

/* A shortcuts.vdf as Steam writes it: one shortcut with a field PokeDaisy doesn't know (a uint64) and a tag. */
static const unsigned char STEAM_FILE[] =
    "\x00shortcuts\x00"
    "\x00"
    "0\x00"
    "\x02"
    "appid\x00\x11\x22\x33\x84"
    "\x01"
    "AppName\x00Some Game\x00"
    "\x01"
    "Exe\x00\"C:\\Games\\some.exe\"\x00"
    "\x07"
    "Mystery\x00\x01\x02\x03\x04\x05\x06\x07\x08"
    "\x00tags\x00\x01"
    "0\x00" "Favorites\x00\x08"
    "\x08"
    "\x08"
    "\x08";

int main(void) {
  // Steam's ids: CRC-32 of the quoted Exe and the name, top bit set (as Steam ROM Manager works them out).
  assert(steam_shortcut_id("\"C:\\PD\\PokeDaisy.exe\"", "My Game") == 3586542134u);
  assert(steam_shortcut_id("\"/home/deck/PD/PokeDaisy\"", "Pok\xc3\xa9mon Emerald") == 3033629432u);

  // Read and written back byte for byte, unknown types included.
  struct vdf_node root;
  size_t len = sizeof STEAM_FILE - 1;
  assert(vdf_parse(STEAM_FILE, len, &root));
  struct vdf_node *list = vdf_get(&root, "SHORTCUTS");
  assert(list && list->count == 1);
  assert(!strcmp(vdf_get(&list->kids[0], "appname")->str, "Some Game"));
  assert(vdf_get(&list->kids[0], "mystery")->num == 0x0807060504030201ull);
  size_t outLen = 0;
  unsigned char *out = vdf_write(&root, &outLen);
  assert(out && outLen == len && !memcmp(out, STEAM_FILE, len));
  free(out);
  vdf_free(&root);
  // Junk, a cut-off file and an unknown type are refused (so never replaced).
  assert(!vdf_parse((const unsigned char *)"hello", 5, &root));
  assert(!vdf_parse(STEAM_FILE, len - 3, &root));
  assert(!vdf_parse((const unsigned char *)"\x05x\x00\x01\x08", 5, &root));

  // loginusers.vdf: the account marked MostRecent, as its userdata folder's name.
  char acct[32];
  const char *login = "\"users\"\n{\n\t\"76561197960265729\"\n\t{\n\t\t\"AccountName\"\t\t\"a\"\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n"
                      "\t\"76561198000000000\"\n\t{\n\t\t\"AccountName\"\t\t\"b\"\n\t\t\"MostRecent\"\t\t\"1\"\n\t}\n}\n";
  assert(steam_recent_account(login, acct, sizeof acct) && !strcmp(acct, "39734272"));
  const char *one = "\"users\"\n{\n\t\"76561197960265738\"\n\t{\n\t\t\"MostRecent\"\t\t\"0\"\n\t}\n}\n";
  assert(steam_recent_account(one, acct, sizeof acct) && !strcmp(acct, "10"));
  assert(!steam_recent_account("\"users\"\n{\n}\n", acct, sizeof acct));

  // Adding: into a config folder with Steam's file in it.
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/pd-steam-XXXXXX", pocket_temp_root());
  char *dir = pocket_mkdtemp(tmpl);
  assert(dir);
  char path[1400], art[1400];
  snprintf(path, sizeof path, "%s/shortcuts.vdf", dir);
  spit(path, STEAM_FILE, len);
  snprintf(art, sizeof art, "%s/cover.jpg", dir);
  spit(art, "\xff\xd8jpeg", 6);
  unsigned char *icon = calloc(STEAM_ICON_SIZE * STEAM_ICON_SIZE, 4);
  struct steam_game games[2] = {
      {.name = "My Game", .rom = "D:\\Games\\My Game.gba", .art = art, .icon = icon},
      {.name = "Other", .rom = "D:\\Games\\Other.gbc"},
  };
  assert(steam_add_games(dir, "C:\\PD\\PokeDaisy.exe", "C:\\PD\\DATA", games, 2) == 2);
  assert(games[0].result == STEAM_ADDED && games[0].id == 3586542134u && games[1].result == STEAM_ADDED);
  // The backup is the file as it was.
  size_t bl = 0;
  char bpath[1500];
  snprintf(bpath, sizeof bpath, "%s.pokedaisy-backup", path);
  unsigned char *b = slurp(bpath, &bl);
  assert(b && bl == len && !memcmp(b, STEAM_FILE, len));
  free(b);
  // The new file: Steam's shortcut untouched, then ours.
  unsigned char *now = slurp(path, &bl);
  assert(vdf_parse(now, bl, &root));
  list = vdf_get(&root, "shortcuts");
  assert(list->count == 3 && !strcmp(list->kids[1].key, "1") && !strcmp(list->kids[2].key, "2"));
  assert(vdf_get(&list->kids[0], "mystery")->num == 0x0807060504030201ull);
  struct vdf_node *e = &list->kids[1];
  assert((uint32_t)vdf_get(e, "appid")->num == 3586542134u);
  assert(!strcmp(vdf_get(e, "Exe")->str, "\"C:\\PD\\PokeDaisy.exe\""));
  assert(!strcmp(vdf_get(e, "StartDir")->str, "\"C:\\PD\""));
  assert(!strcmp(vdf_get(e, "LaunchOptions")->str, "--data \"C:\\PD\\DATA\" \"D:\\Games\\My Game.gba\""));
  assert(!strcmp(vdf_get(vdf_get(e, "tags"), "0")->str, "PokeDaisy"));
  assert(strstr(vdf_get(e, "icon")->str, "3586542134_icon.png"));
  assert(!*vdf_get(&list->kids[2], "icon")->str); // no art, no icon: Steam shows PokeDaisy's own
  vdf_free(&root);
  free(now);
  // The art: the cover as the tall capsule (its own type kept), the icon as a PNG.
  snprintf(path, sizeof path, "%s/grid/3586542134p.jpg", dir);
  b = slurp(path, &bl);
  assert(b && bl == 6 && !memcmp(b, "\xff\xd8jpeg", 6));
  free(b);
  snprintf(path, sizeof path, "%s/grid/3586542134_icon.png", dir);
  assert(pocket_exists(path));
  // Again: both there already, nothing added, the file left alone; the player's own capsule is never replaced.
  snprintf(path, sizeof path, "%s/grid/3586542134p.jpg", dir);
  spit(path, "mine", 4);
  assert(steam_add_games(dir, "C:\\PD\\PokeDaisy.exe", "C:\\PD\\DATA", games, 2) == 0);
  assert(games[0].result == STEAM_THERE && games[1].result == STEAM_THERE);
  b = slurp(path, &bl);
  assert(bl == 4 && !memcmp(b, "mine", 4));
  free(b);
  // A file it can't read is never touched.
  snprintf(path, sizeof path, "%s/shortcuts.vdf", dir);
  spit(path, "not a vdf", 9);
  assert(steam_add_games(dir, "C:\\PD\\PokeDaisy.exe", "C:\\PD\\DATA", games, 1) == -1);
  b = slurp(path, &bl);
  assert(bl == 9 && !memcmp(b, "not a vdf", 9));
  free(b);
  // No file yet (a new Steam account): made from nothing.
  pocket_remove(path);
  assert(steam_add_games(dir, "/opt/pd/PokeDaisy", "/opt/pd", games + 1, 1) == 1);
  now = slurp(path, &bl);
  assert(now && vdf_parse(now, bl, &root) && vdf_get(&root, "shortcuts")->count == 1);
  assert(!memcmp(now, "\x00shortcuts\x00\x00" "0\x00", 13) && now[bl - 1] == 8 && now[bl - 2] == 8);
  vdf_free(&root);
  free(now);
  free(icon);
  puts("steam tests passed");
  return 0;
}
