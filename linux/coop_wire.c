/* GPL-3.0, see ../NOTICE. The co-op link's messages (coop_wire.h). */
#include "coop_wire.h"
#include "coop_crypto.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char B32[] = "abcdefghijklmnopqrstuvwxyz234567";

size_t coop_wire(int type, const uint8_t *payload, size_t size, uint8_t *out, size_t cap) {
  if (type < 1 || type > 0xFFFF || size + 2 > cap || size > 65534)
    return 0;
  out[0] = (uint8_t)(type >> 8);
  out[1] = (uint8_t)type;
  if (size)
    memcpy(out + 2, payload, size);
  return size + 2;
}

int coop_wire_type(const uint8_t *frame, size_t size, const uint8_t **payload, size_t *payloadSize) {
  if (size < 2 || size > 65536)
    return 0;
  *payload = frame + 2;
  *payloadSize = size - 2;
  return frame[0] << 8 | frame[1];
}

/* ---- tickets ---- */

static size_t base32(const uint8_t *in, size_t size, char *out) {
  size_t n = 0;
  unsigned acc = 0;
  int bits = 0;
  for (size_t i = 0; i < size; i++) {
    acc = (acc << 8) | in[i];
    bits += 8;
    while (bits >= 5) {
      out[n++] = B32[(acc >> (bits - 5)) & 31];
      bits -= 5;
    }
    acc &= (1u << bits) - 1;
  }
  if (bits > 0)
    out[n++] = B32[(acc << (5 - bits)) & 31];
  return n;
}

/* The bytes of TEXT, or -1 for a character outside the alphabet or pad bits that aren't zero. */
static int unbase32(const char *text, uint8_t *out, size_t cap) {
  size_t n = 0;
  unsigned acc = 0;
  int bits = 0;
  for (const char *c = text; *c; c++) {
    const char *at = strchr(B32, *c);
    if (!at || !*c)
      return -1;
    acc = (acc << 5) | (unsigned)(at - B32);
    bits += 5;
    if (bits >= 8) {
      if (n >= cap)
        return -1;
      out[n++] = (uint8_t)((acc >> (bits - 8)) & 0xFF);
      bits -= 8;
      acc &= (1u << bits) - 1;
    }
  }
  if (bits >= 5 || acc != 0)
    return -1;
  return (int)n;
}

bool coop_is_ticket(const char *s) {
  size_t n = strlen(s);
  if (n < 4 + 56 || n > 4 + 205 || strncmp(s, "pdco", 4))
    return false;
  for (size_t i = 4; i < n; i++)
    if (!strchr(B32, s[i]) || !s[i])
      return false;
  return true;
}

bool coop_ticket_encode(const uint8_t peer[32], const uint8_t *secret, char *out, size_t cap) {
  uint8_t raw[1 + 32 + 1 + 16 + 1];
  size_t n = 0;
  raw[n++] = 1;
  memcpy(raw + n, peer, 32);
  n += 32;
  raw[n++] = secret ? 1 : 0;
  if (secret) {
    memcpy(raw + n, secret, 16);
    n += 16;
  }
  raw[n++] = 0; // no addresses
  if (cap < 4 + (n * 8 + 4) / 5 + 1)
    return false;
  memcpy(out, "pdco", 4);
  size_t len = base32(raw, n, out + 4);
  out[4 + len] = 0;
  return true;
}

bool coop_ticket_decode(const char *ticket, uint8_t peer[32], uint8_t secret[16], bool *hasSecret) {
  if (!coop_is_ticket(ticket))
    return false;
  uint8_t raw[160];
  int n = unbase32(ticket + 4, raw, sizeof raw);
  int i = 0;
  if (n < 1 || raw[i++] != 1 || n - i < 32)
    return false;
  memcpy(peer, raw + i, 32);
  i += 32;
  if (n - i < 1)
    return false;
  int flags = raw[i++];
  if (flags & ~1)
    return false;
  *hasSecret = flags & 1;
  if (*hasSecret) {
    if (n - i < 16)
      return false;
    memcpy(secret, raw + i, 16);
    i += 16;
  }
  if (n - i < 1)
    return false;
  int count = raw[i++];
  if (count > 4)
    return false;
  for (int k = 0; k < count; k++) {
    if (n - i < 1)
      return false;
    int fam = raw[i++], len = fam == 4 ? 4 : fam == 6 ? 16 : -1;
    if (len < 0 || n - i < len + 2)
      return false;
    i += len;
    int port = raw[i] << 8 | raw[i + 1];
    i += 2;
    if (!port)
      return false;
  }
  return i == n;
}

void coop_invite_room(const uint8_t secret[16], char out[33]) {
  static const char data[] = "pokedaisy coop invite";
  uint8_t tag[32];
  coop_hmac_sha256(secret, 16, data, sizeof data - 1, tag);
  for (int i = 0; i < 16; i++)
    snprintf(out + 2 * i, 3, "%02x", tag[i]);
}

/* ---- the lobby ---- */

struct writer {
  uint8_t *out;
  size_t cap, n;
  bool bad;
};

static void w_u8(struct writer *w, int v) {
  if (w->n + 1 > w->cap)
    w->bad = true;
  else
    w->out[w->n++] = (uint8_t)v;
}

static void w_str(struct writer *w, const char *s) {
  size_t len = strlen(s);
  if (len > 255 || w->n + 1 + len > w->cap) {
    w->bad = true;
    return;
  }
  w->out[w->n++] = (uint8_t)len;
  memcpy(w->out + w->n, s, len);
  w->n += len;
}

size_t coop_lobby_host(uint8_t *out, size_t cap, bool listed, const char *invite, const char *game, const char *name) {
  struct writer w = {out, cap, 0, false};
  w_u8(&w, COOP_LOBBY_HOST);
  w_u8(&w, listed ? 1 : 0);
  w_str(&w, invite);
  w_str(&w, game);
  w_str(&w, name);
  return w.bad ? 0 : w.n;
}

size_t coop_lobby_find(uint8_t *out, size_t cap, const char *code) {
  struct writer w = {out, cap, 0, false};
  w_u8(&w, COOP_LOBBY_FIND);
  w_str(&w, code);
  return w.bad ? 0 : w.n;
}

size_t coop_lobby_unhost(uint8_t *out, size_t cap) {
  if (!cap)
    return 0;
  out[0] = COOP_LOBBY_UNHOST;
  return 1;
}

static bool r_str(const uint8_t *b, size_t size, size_t *i, char *out, size_t cap) {
  if (*i >= size)
    return false;
  size_t len = b[(*i)++];
  if (*i + len > size)
    return false;
  if (out) {
    if (len + 1 > cap)
      return false;
    memcpy(out, b + *i, len);
    out[len] = 0;
  }
  *i += len;
  return true;
}

bool coop_lobby_decode(const uint8_t *b, size_t size, struct coop_lobby_answer *a) {
  memset(a, 0, sizeof *a);
  if (size < 1)
    return false;
  size_t i = 1;
  a->kind = b[0];
  switch (b[0]) {
  case COOP_LOBBY_HOSTED:
  case COOP_LOBBY_FOUND:
    if (!r_str(b, size, &i, a->text, sizeof a->text))
      return false;
    if (strlen(a->text) != (size_t)b[1]) // a NUL inside
      return false;
    break;
  case COOP_LOBBY_ROOMS: {
    if (i >= size)
      return false;
    int count = b[i++];
    for (int k = 0; k < count; k++) {
      if (!r_str(b, size, &i, NULL, 0) || !r_str(b, size, &i, NULL, 0) || i + 2 > size)
        return false;
      i += 2;
    }
    break;
  }
  case COOP_LOBBY_ERROR:
    if (i + 2 > size)
      return false;
    a->request = b[i++];
    a->reason = b[i++];
    break;
  default:
    return false;
  }
  return i == size;
}

bool coop_code_normalize(const char *text, char out[7]) {
  if (strlen(text) > 32)
    return false;
  int n = 0;
  for (const char *c = text; *c; c++) {
    if (*c == ' ' || *c == '-')
      continue;
    char u = (char)toupper((unsigned char)*c);
    if (n >= 6 || !strchr(COOP_CODE_ALPHABET, u) || !u)
      return false;
    out[n++] = u;
  }
  out[n] = 0;
  return n == 6;
}

void coop_code_show(const char *code, char out[8]) {
  if (strlen(code) == 6)
    snprintf(out, 8, "%.3s-%.3s", code, code + 3);
  else
    snprintf(out, 8, "%.7s", code);
}

void coop_game_key(const uint8_t sha1[20], char out[17]) {
  for (int i = 0; i < 8; i++)
    snprintf(out + 2 * i, 3, "%02x", sha1[i]);
}

/* ---- HELLO ---- */

static bool version_ok(const char *v) {
  size_t n = strlen(v);
  if (n < 1 || n > 32)
    return false;
  for (size_t i = 0; i < n; i++)
    if (!isalnum((unsigned char)v[i]) && v[i] != '.' && v[i] != '+' && v[i] != '-')
      return false;
  return true;
}

size_t coop_hello_encode(const struct coop_hello *h, uint8_t *out, size_t cap) {
  size_t vlen = strlen(h->appVersion), tlen = strlen(h->ticket);
  if (!version_ok(h->appVersion) || (tlen && !coop_is_ticket(h->ticket)))
    return 0;
  size_t need = 2 + 1 + vlen + 20 + 2 + 2 + 8 + 1 + 2 + tlen;
  if (need > cap)
    return 0;
  size_t n = 0;
  out[n++] = (uint8_t)(h->protocol >> 8);
  out[n++] = (uint8_t)h->protocol;
  out[n++] = (uint8_t)vlen;
  memcpy(out + n, h->appVersion, vlen);
  n += vlen;
  memcpy(out + n, h->romSha1, 20);
  n += 20;
  out[n++] = (uint8_t)(h->trainerId >> 8);
  out[n++] = (uint8_t)h->trainerId;
  out[n++] = (uint8_t)(h->secretId >> 8);
  out[n++] = (uint8_t)h->secretId;
  memcpy(out + n, h->name, 8);
  n += 8;
  out[n++] = h->female ? 1 : 0;
  out[n++] = (uint8_t)(tlen >> 8);
  out[n++] = (uint8_t)tlen;
  memcpy(out + n, h->ticket, tlen);
  return n + tlen;
}

bool coop_hello_decode(const uint8_t *b, size_t size, struct coop_hello *h) {
  memset(h, 0, sizeof *h);
  size_t p = 0;
  if (size < 3)
    return false;
  h->protocol = b[0] << 8 | b[1];
  size_t vlen = b[2];
  p = 3;
  if (vlen < 1 || vlen > 32 || size - p < vlen + 20 + 2 + 2 + 8 + 1 + 2)
    return false;
  memcpy(h->appVersion, b + p, vlen);
  h->appVersion[vlen] = 0;
  p += vlen;
  if (strlen(h->appVersion) != vlen || !version_ok(h->appVersion))
    return false;
  memcpy(h->romSha1, b + p, 20);
  p += 20;
  h->trainerId = (uint16_t)(b[p] << 8 | b[p + 1]);
  h->secretId = (uint16_t)(b[p + 2] << 8 | b[p + 3]);
  p += 4;
  memcpy(h->name, b + p, 8);
  p += 8;
  if (b[p] > 1)
    return false;
  h->female = b[p++] == 1;
  size_t tlen = (size_t)(b[p] << 8 | b[p + 1]);
  p += 2;
  if (tlen > 2048 || size - p != tlen)
    return false;
  if (tlen) {
    if (tlen >= sizeof h->ticket)
      return false; // a ticket is at most 209 characters (CoopInvite's pattern)
    memcpy(h->ticket, b + p, tlen);
    h->ticket[tlen] = 0;
    if (strlen(h->ticket) != tlen || !coop_is_ticket(h->ticket))
      return false;
  }
  return true;
}

bool coop_hello_same_save(const struct coop_hello *a, const struct coop_hello *b) {
  static const uint8_t none[8];
  bool unknown = !a->trainerId && !a->secretId && !memcmp(a->name, none, 8);
  return !unknown && a->trainerId == b->trainerId && a->secretId == b->secretId && !memcmp(a->name, b->name, 8);
}

/* ---- Gen 3 saves ---- */

void coop_gen3_name(const uint8_t name[8], char out[9]) {
  int n = 0;
  for (int i = 0; i < 7 && name[i] != 0xFF; i++) {
    uint8_t c = name[i];
    char ch = '?';
    if (c >= 0xBB && c <= 0xD4)
      ch = (char)('A' + c - 0xBB);
    else if (c >= 0xD5 && c <= 0xEE)
      ch = (char)('a' + c - 0xD5);
    else if (c >= 0xA1 && c <= 0xAA)
      ch = (char)('0' + c - 0xA1);
    else if (c == 0x00)
      ch = ' ';
    else if (c == 0xAB)
      ch = '!';
    else if (c == 0xAC)
      ch = '?';
    else if (c == 0xAD)
      ch = '.';
    else if (c == 0xAE)
      ch = '-';
    out[n++] = ch;
  }
  out[n] = 0;
}

static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

bool coop_gen3_save_trainer(const uint8_t *save, size_t size, uint16_t *trainerId, uint16_t *secretId,
                            uint8_t name[8], bool *female) {
  // Two copies of 14 sections of 4 KB; a section's footer: u16 id at 0xFF4, the signature 0x08012025 at 0xFF8 and
  // the save counter at 0xFFC. The trainer is section 0: the name (8 bytes), the gender, then the u32 trainer id.
  if (size < 0x1C000)
    return false;
  const uint8_t *best = NULL;
  uint32_t bestCount = 0;
  for (int slot = 0; slot < 2; slot++)
    for (int s = 0; s < 14; s++) {
      const uint8_t *sec = save + slot * 0xE000 + s * 0x1000;
      if (le32(sec + 0xFF8) != 0x08012025 || (sec[0xFF4] | sec[0xFF5] << 8) != 0)
        continue;
      uint32_t count = le32(sec + 0xFFC);
      if (!best || count > bestCount)
        best = sec, bestCount = count;
    }
  if (!best)
    return false;
  memcpy(name, best, 8);
  *female = best[8] == 1;
  uint32_t id = le32(best + 0x0A);
  *trainerId = (uint16_t)id;
  *secretId = (uint16_t)(id >> 16);
  return true;
}
