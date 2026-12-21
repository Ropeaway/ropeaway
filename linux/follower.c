/* GPL-3.0. FOLLOWER: which creature walks behind the player. See follower.h. */
#include "follower.h"

#include "follower_names.h"

#include <string.h>

void follower_key(const char *name, char *out, size_t size) {
  size_t o = 0;
  const unsigned char *s = (const unsigned char *)(name ? name : "");
  while (*s && o + 1 < size) {
    if (s[0] == 0xE2 && s[1] == 0x99 && (s[2] == 0x80 || s[2] == 0x82)) { // the female / male signs
      out[o++] = s[2] == 0x80 ? 'F' : 'M';
      s += 3;
      continue;
    }
    unsigned char c = *s++;
    if (c >= 'a' && c <= 'z')
      c = (unsigned char)(c - 'a' + 'A');
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
      out[o++] = (char)c;
  }
  out[o] = 0;
}

/* The first real dex number named KEY, or 0. */
static int by_key(const char *key) {
  if (!*key)
    return 0;
  for (int n = 1; n < FOLLOWER_NAMES; n++)
    if (!strcmp(FOLLOWER_KEYS[n], key))
      return n;
  return 0;
}

int follower_national(int tableNational, const char *name, bool english) {
  char k[64];
  follower_key(name, k, sizeof k);
  if (!*k || !english)
    return tableNational > 0 ? tableNational : 0;
  int n = by_key(k);
  if (n)
    return n;
  // A form of the table's creature, or its name cut short: one name starts or ends with the other.
  if (tableNational < 1 || tableNational >= FOLLOWER_NAMES)
    return 0;
  const char *own = FOLLOWER_KEYS[tableNational];
  const char *lng = strlen(k) >= strlen(own) ? k : own, *sht = lng == k ? own : k;
  size_t ll = strlen(lng), sl = strlen(sht);
  if (sl < 4 || ll - sl > 4)
    return 0;
  return !strncmp(lng, sht, sl) || !strcmp(lng + ll - sl, sht) ? tableNational : 0;
}

bool follower_english(const char *const *names, int count) {
  static bool seen[FOLLOWER_NAMES];
  memset(seen, 0, sizeof seen);
  int known = 0;
  char k[64];
  for (int i = 0; i < count; i++) {
    follower_key(names[i], k, sizeof k);
    int n = by_key(k);
    if (n && !seen[n]) {
      seen[n] = true;
      known++;
    }
  }
  return known >= 150;
}

int follower_pick(const int *national, const int *level, int count, bool highest, const bool *hasSprite, int hasCount) {
#define HAS(n) ((n) > 0 && (n) < hasCount && hasSprite[n])
  if (count > 0 && HAS(national[0]))
    return national[0];
  if (!highest)
    return 0;
  int best = 0, bestLevel = -1;
  for (int i = 0; i < count; i++)
    if (HAS(national[i]) && level[i] > bestLevel) {
      best = national[i];
      bestLevel = level[i];
    }
  return best;
#undef HAS
}
