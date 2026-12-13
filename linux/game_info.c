/* GPL-3.0, see ../NOTICE. Game info (game_info.h). */
#include "game_info.h"

#include <string.h>

#include "game_info_gen.h"

void game_info_plain(const char *name, char *out, size_t size) {
  size_t n = 0;
  int depth = 0; // inside (...) or [...]: a version or a title id, never part of the name
  if (!size)
    return;
  for (const unsigned char *p = (const unsigned char *)name; *p && n + 1 < size; p++) {
    char ch = 0;
    if (*p == '(' || *p == '[')
      depth++;
    else if ((*p == ')' || *p == ']') && depth > 0)
      depth--;
    else if (depth > 0)
      continue;
    else if (*p >= 'a' && *p <= 'z')
      ch = (char)*p;
    else if (*p >= 'A' && *p <= 'Z')
      ch = (char)(*p - 'A' + 'a');
    else if (*p >= '0' && *p <= '9')
      ch = (char)*p;
    else if (p[0] == 0xC3 && (p[1] == 0xA9 || p[1] == 0x89)) { // é, É
      ch = 'e';
      p++;
    }
    if (ch)
      out[n++] = ch;
  }
  out[n] = 0;
  if (!strncmp(out, "pokemon", 7) && out[7])
    memmove(out, out + 7, n - 7 + 1);
}

const struct game_info *game_info_find(const char *name) {
  char plain[256];
  game_info_plain(name ? name : "", plain, sizeof plain);
  if (!plain[0])
    return NULL;
  for (int i = 0; i < GAME_INFO_COUNT; i++)
    for (int k = 0; k < GAME_INFO_NAMES && GAME_INFO[i].names[k]; k++)
      if (!strcmp(GAME_INFO[i].names[k], plain))
        return &GAME_INFO[i];
  return NULL;
}

int game_info_count(void) { return GAME_INFO_COUNT; }
const struct game_info *game_info_at(int i) { return i >= 0 && i < GAME_INFO_COUNT ? &GAME_INFO[i] : NULL; }
