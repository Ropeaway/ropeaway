/* LINK PLAY > ONLINE's pieces: the crypto against published vectors, the Noise handshake against the app's test
 * vectors, the wire formats, the channel, the cable's checks, the key file; and, with POCKET_COOP_RELAY naming a relay
 * on this computer (server/coop-relay run with BIND_HOST=127.0.0.1), two sides meeting through its lobby and a room. */
#include "../app/src/main/cpp/pk_link_net.h"
#include "coop_crypto.h"
#include "coop_noise.h"
#include "coop_wire.h"
#include "coop_ws.h"
#include "link_online.h"
#include "pocket_os.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void unhex(const char *s, uint8_t *out, size_t n) {
  for (size_t i = 0; i < n; i++) {
    unsigned v;
    assert(sscanf(s + 2 * i, "%2x", &v) == 1);
    out[i] = (uint8_t)v;
  }
}
static void expect_hex(const uint8_t *got, const char *want) {
  size_t n = strlen(want) / 2;
  uint8_t *w = malloc(n ? n : 1);
  unhex(want, w, n);
  if (memcmp(got, w, n)) {
    fprintf(stderr, "want %s, got ", want);
    for (size_t i = 0; i < n; i++)
      fprintf(stderr, "%02x", got[i]);
    fprintf(stderr, "\n");
    assert(0);
  }
  free(w);
}

static void test_hashes(void) {
  uint8_t d[32];
  coop_sha1("abc", 3, d);
  expect_hex(d, "a9993e364706816aba3e25717850c26c9cd0d89d");
  coop_sha256("abc", 3, d);
  expect_hex(d, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  // Across a block boundary, added in pieces.
  struct coop_sha256 s;
  coop_sha256_init(&s);
  const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  for (const char *c = m; *c; c++)
    coop_sha256_add(&s, c, 1);
  coop_sha256_done(&s, d);
  expect_hex(d, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
  // RFC 4231 test case 2.
  coop_hmac_sha256((const uint8_t *)"Jefe", 4, "what do ya want for nothing?", 28, d);
  expect_hex(d, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

static void test_x25519(void) {
  uint8_t k[32], u[32], out[32], a[32], b[32], ab[32], ba[32];
  // RFC 7748 5.2.
  unhex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4", k, 32);
  unhex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c", u, 32);
  assert(coop_x25519(out, k, u));
  expect_hex(out, "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");
  // RFC 7748 6.1 (the app's CoopKeysTest).
  unhex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", a, 32);
  unhex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb", b, 32);
  coop_x25519_public(out, a);
  expect_hex(out, "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a");
  uint8_t pa[32], pb[32];
  coop_x25519_public(pa, a);
  coop_x25519_public(pb, b);
  assert(coop_x25519(ab, a, pb) && coop_x25519(ba, b, pa));
  assert(!memcmp(ab, ba, 32));
  expect_hex(ab, "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
  // A low-order point gives all zeros: refused.
  memset(u, 0, 32);
  assert(!coop_x25519(out, a, u));
}

static void test_gcm(void) {
  uint8_t key[32] = {0}, iv[12] = {0}, zero[16] = {0}, out[64], back[64];
  // The GCM paper's test cases 13 and 14 (AES-256, all-zero key and nonce).
  coop_aes_gcm_seal(key, iv, NULL, 0, NULL, 0, out);
  expect_hex(out, "530f8afbc74536b9a963b4f1c4cb738b");
  coop_aes_gcm_seal(key, iv, NULL, 0, zero, 16, out);
  expect_hex(out, "cea7403d4d606b6e074ec5d3baf39d18d0d1c8a799996bf0265b98b5d48ab919");
  assert(coop_aes_gcm_open(key, iv, NULL, 0, out, 32, back) && !memcmp(back, zero, 16));
  out[3] ^= 1;
  assert(!coop_aes_gcm_open(key, iv, NULL, 0, out, 32, back));
  out[3] ^= 1;
  out[31] ^= 0x80;
  assert(!coop_aes_gcm_open(key, iv, NULL, 0, out, 32, back));
  uint8_t r1[32], r2[32];
  assert(coop_random(r1, 32) && coop_random(r2, 32) && memcmp(r1, r2, 32));
}

/* The value of KEY ("...": "hex") in JSON after FROM; NULL when there is none. */
static const char *json_hex(const char *from, const char *key, uint8_t *out, size_t *size) {
  char pat[64];
  snprintf(pat, sizeof pat, "\"%s\": \"", key);
  const char *at = strstr(from, pat);
  if (!at)
    return NULL;
  at += strlen(pat);
  size_t n = strcspn(at, "\"") / 2;
  unhex(at, out, n);
  *size = n;
  return at;
}

static void test_noise_vectors(void) {
  FILE *f = fopen(NOISE_VECTORS, "rb");
  assert(f);
  static char json[1 << 16];
  size_t len = fread(json, 1, sizeof json - 1, f);
  fclose(f);
  json[len] = 0;
  uint8_t prologue[64], is[32], ie[32], irs[32], rsec[32], re[32], hash[32], payload[256], want[512], buf[512],
      got[512];
  size_t n, prologueSize;
  assert(json_hex(json, "init_prologue", prologue, &prologueSize));
  assert(json_hex(json, "init_static", is, &n) && n == 32);
  assert(json_hex(json, "init_ephemeral", ie, &n) && n == 32);
  assert(json_hex(json, "init_remote_static", irs, &n) && n == 32);
  assert(json_hex(json, "resp_static", rsec, &n) && n == 32);
  assert(json_hex(json, "resp_ephemeral", re, &n) && n == 32);
  assert(json_hex(json, "handshake_hash", hash, &n) && n == 32);
  struct coop_noise ini, res;
  coop_noise_init(&ini, true, is, irs, prologue, prologueSize, ie);
  coop_noise_init(&res, false, rsec, NULL, prologue, prologueSize, re);
  struct coop_cipher itx, irx, rtx, rrx;
  const char *at = strstr(json, "\"messages\"");
  assert(at);
  for (int i = 0;; i++) {
    size_t p, c;
    const char *next = json_hex(at, "payload", payload, &p);
    if (!next)
      break;
    at = json_hex(next, "ciphertext", want, &c);
    assert(at);
    bool fromInit = i % 2 == 0;
    if (i < 2) {
      int w = coop_noise_write(fromInit ? &ini : &res, payload, p, buf, sizeof buf);
      assert(w == (int)c && !memcmp(buf, want, c));
      int r = coop_noise_read(fromInit ? &res : &ini, buf, (size_t)w, got, sizeof got);
      assert(r == (int)p && !memcmp(got, payload, p));
      if (i == 1) {
        assert(coop_noise_done(&ini) && coop_noise_done(&res));
        assert(!memcmp(ini.h, hash, 32) && !memcmp(res.h, hash, 32));
        coop_noise_split(&ini, &itx, &irx);
        coop_noise_split(&res, &rtx, &rrx);
      }
    } else {
      assert(coop_cipher_seal(fromInit ? &itx : &rtx, payload, p, buf));
      assert(p + 16 == c && !memcmp(buf, want, c));
      assert(coop_cipher_open(fromInit ? &rrx : &irx, buf, c, got) && !memcmp(got, payload, p));
    }
  }
  // A changed byte in message 1 kills the responder's handshake.
  coop_noise_init(&ini, true, is, irs, prologue, prologueSize, ie);
  coop_noise_init(&res, false, rsec, NULL, prologue, prologueSize, re);
  int w = coop_noise_write(&ini, payload, 4, buf, sizeof buf);
  buf[w - 1] ^= 1;
  assert(coop_noise_read(&res, buf, (size_t)w, got, sizeof got) < 0);
}

static void test_wire(void) {
  uint8_t frame[64], key[32], secret[16], k2[32], s2[16];
  const uint8_t *payload;
  size_t size;
  assert(coop_wire(PK_CABLE_XFER, (const uint8_t *)"\1\2", 2, frame, sizeof frame) == 4);
  assert(frame[0] == 0x04 && frame[1] == 0x11);
  assert(coop_wire_type(frame, 4, &payload, &size) == PK_CABLE_XFER && size == 2 && payload[1] == 2);
  assert(coop_wire_type(frame, 1, &payload, &size) == 0);
  // The ticket and the invite room, against values worked out from the app's layout by hand.
  for (int i = 0; i < 32; i++)
    key[i] = (uint8_t)(0x20 + i);
  for (int i = 0; i < 16; i++)
    secret[i] = (uint8_t)i;
  char ticket[256], room[33];
  assert(coop_ticket_encode(key, secret, ticket, sizeof ticket));
  assert(!strcmp(ticket, "pdcoaeqccirdeqssmjzifevcwlbnfyxtamjsgm2dknrxha4tuoz4hu7d6aiaaebagbafaydqqcikbmga2dqpaa"));
  assert(coop_is_ticket(ticket));
  bool has = false;
  assert(coop_ticket_decode(ticket, k2, s2, &has) && has && !memcmp(k2, key, 32) && !memcmp(s2, secret, 16));
  coop_invite_room(secret, room);
  assert(!strcmp(room, "1935f537151d8dc37648718155bd1cc5"));
  // Malformed tickets.
  assert(!coop_ticket_decode("pdco", k2, s2, &has));
  assert(!coop_ticket_decode("xyzwaeqccirdeqssmjzifevcwlbnfyxtamjsgm2dknrxha4tuoz4hu7d6aiaaebagbafaydqqcikbmga2dqpaa", k2,
                             s2, &has));
  char bad[256];
  snprintf(bad, sizeof bad, "%s", ticket);
  bad[4] = '9'; // not base32
  assert(!coop_ticket_decode(bad, k2, s2, &has));
  bad[4] = 'a';
  bad[5] = 'a'; // version 0
  assert(!coop_ticket_decode(bad, k2, s2, &has));
  // The lobby.
  uint8_t b[600];
  size_t n = coop_lobby_host(b, sizeof b, false, ticket, "0123456789abcdef", "LINK PLAY");
  assert(n && b[0] == COOP_LOBBY_HOST && b[1] == 0);
  n = coop_lobby_find(b, sizeof b, "K7Q4MX");
  assert(n == 8 && b[0] == COOP_LOBBY_FIND && b[1] == 6 && !memcmp(b + 2, "K7Q4MX", 6));
  struct coop_lobby_answer a;
  uint8_t hosted[] = {COOP_LOBBY_HOSTED, 6, 'K', '7', 'Q', '4', 'M', 'X'};
  assert(coop_lobby_decode(hosted, sizeof hosted, &a) && a.kind == COOP_LOBBY_HOSTED && !strcmp(a.text, "K7Q4MX"));
  uint8_t err[] = {COOP_LOBBY_ERROR, COOP_LOBBY_FIND, COOP_LOBBY_NOT_FOUND};
  assert(coop_lobby_decode(err, sizeof err, &a) && a.kind == COOP_LOBBY_ERROR && a.reason == COOP_LOBBY_NOT_FOUND);
  uint8_t shortOne[] = {COOP_LOBBY_HOSTED, 7, 'K'};
  assert(!coop_lobby_decode(shortOne, sizeof shortOne, &a));
  char code[7], shown[8];
  assert(coop_code_normalize("k7q-4mx", code) && !strcmp(code, "K7Q4MX"));
  coop_code_show(code, shown);
  assert(!strcmp(shown, "K7Q-4MX"));
  assert(!coop_code_normalize("K7Q4M", code) && !coop_code_normalize("K7Q4M0", code) &&
         !coop_code_normalize("K7Q4MXX", code) && !coop_code_normalize("K7Q4MI", code));
  char game[17];
  uint8_t sha[20];
  for (int i = 0; i < 20; i++)
    sha[i] = (uint8_t)(0xA0 + i);
  coop_game_key(sha, game);
  assert(!strcmp(game, "a0a1a2a3a4a5a6a7"));
  // HELLO.
  struct coop_hello h, back;
  memset(&h, 0, sizeof h);
  h.protocol = COOP_LINK_PROTOCOL;
  snprintf(h.appVersion, sizeof h.appVersion, "0.4.44");
  memcpy(h.romSha1, sha, 20);
  h.trainerId = 12345;
  h.secretId = 54321;
  memcpy(h.name, "\xBB\xBC\xBD\xFF\0\0\0\0", 8);
  h.female = true;
  uint8_t hb[512];
  n = coop_hello_encode(&h, hb, sizeof hb);
  assert(n == 2 + 1 + 6 + 20 + 2 + 2 + 8 + 1 + 2);
  assert(coop_hello_decode(hb, n, &back) && back.protocol == COOP_LINK_PROTOCOL && !strcmp(back.appVersion, "0.4.44") &&
         back.trainerId == 12345 && back.secretId == 54321 && back.female && !back.ticket[0]);
  assert(coop_hello_same_save(&h, &back));
  back.trainerId++;
  assert(!coop_hello_same_save(&h, &back));
  assert(!coop_hello_decode(hb, n - 1, &back) && !coop_hello_decode(hb, 3, &back));
  hb[3] = ' '; // a version character the app refuses
  assert(!coop_hello_decode(hb, n, &back));
  char name[9];
  coop_gen3_name(h.name, name);
  assert(!strcmp(name, "ABC"));
  // A save with nobody in it is no one's: never the same save as anyone's.
  struct coop_hello none;
  memset(&none, 0, sizeof none);
  assert(!coop_hello_same_save(&none, &none));
}

/* A Gen 3 save made by hand: section 0 (the trainer) in both slots, the second one newer. */
static void test_gen3_trainer(void) {
  enum { SECTION = 0x1000, SLOT = 0xE000 };
  uint8_t *save = calloc(1, 0x20000);
  for (int slot = 0; slot < 2; slot++) {
    uint8_t *s = save + slot * SLOT + 3 * SECTION; // section 0 somewhere in the rotation
    s[0] = 0xBB, s[1] = 0xBC, s[2] = 0xFF;          // "AB"
    s[8] = (uint8_t)slot;                           // the newer slot's player is female
    uint32_t id = slot ? (54321u << 16 | 12345u) : (1u << 16 | 2u);
    memcpy(s + 0x0A, &id, 4);
    s[0xFF4] = 0;                          // section id 0
    uint32_t sig = 0x08012025, counter = slot ? 7 : 6;
    memcpy(s + 0xFF8, &sig, 4);
    memcpy(s + 0xFFC, &counter, 4);
  }
  uint16_t tid, sid;
  uint8_t name[8];
  bool female;
  assert(coop_gen3_save_trainer(save, 0x20000, &tid, &sid, name, &female));
  assert(tid == 12345 && sid == 54321 && female && name[0] == 0xBB);
  memset(save, 0, 0x20000);
  assert(!coop_gen3_save_trainer(save, 0x20000, &tid, &sid, name, &female));
  free(save);
}

/* ---- the channel: two ends joined in memory ---- */
static uint8_t pipeBuf[2][8][COOP_MAX_APP_FRAME + 64];
static size_t pipeLen[2][8];
static int pipeCount[2];
static bool pipe_to(void *user, const uint8_t *msg, size_t size) {
  int to = (int)(intptr_t)user;
  assert(pipeCount[to] < 8 && size <= sizeof pipeBuf[0][0]);
  memcpy(pipeBuf[to][pipeCount[to]], msg, size);
  pipeLen[to][pipeCount[to]++] = size;
  return true;
}
/* Everything waiting for END delivered to CH: the last event. */
static enum coop_channel_event deliver(struct coop_channel *ch, int end, uint64_t now, uint8_t *out, size_t *size) {
  enum coop_channel_event last = COOP_CH_NOTHING;
  for (int i = 0; i < pipeCount[end]; i++) {
    enum coop_channel_event e = coop_channel_receive(ch, pipeBuf[end][i], pipeLen[end][i], now, out, size);
    if (e != COOP_CH_NOTHING)
      last = e;
  }
  pipeCount[end] = 0;
  return last;
}

static void test_channel(void) {
  static uint8_t out[COOP_MAX_APP_FRAME + 1];
  uint8_t hs[32], js[32], hp[32];
  assert(coop_random(hs, 32) && coop_random(js, 32));
  coop_x25519_public(hp, hs);
  const char *room = "1935f537151d8dc37648718155bd1cc5";
  struct coop_channel host, joiner;
  size_t size = 0;
  // 0: the host's inbox, 1: the joiner's.
  coop_channel_init(&joiner, true, js, hp, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)0);
  coop_channel_init(&host, false, hs, NULL, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)1);
  coop_channel_begin(&joiner);
  assert(deliver(&host, 0, 1001, out, &size) == COOP_CH_DECIDE);
  assert(coop_channel_answer(&host, 0, 1002) == COOP_CH_OPENED);
  assert(deliver(&joiner, 1, 1003, out, &size) == COOP_CH_OPENED);
  uint8_t f[8];
  size_t fl = coop_wire(PK_CABLE_STATE, (const uint8_t *)"\1", 1, f, sizeof f);
  assert(coop_channel_send(&joiner, f, fl));
  assert(deliver(&host, 0, 1004, out, &size) == COOP_CH_FRAME && size == fl && !memcmp(out, f, fl));
  assert(coop_channel_send(&host, f, fl));
  assert(deliver(&joiner, 1, 1005, out, &size) == COOP_CH_FRAME && size == fl);
  // A replayed message is refused: the channel closes.
  assert(coop_channel_send(&joiner, f, fl));
  memcpy(pipeBuf[0][1], pipeBuf[0][0], pipeLen[0][0]);
  pipeLen[0][1] = pipeLen[0][0];
  pipeCount[0] = 2;
  assert(deliver(&host, 0, 1006, out, &size) == COOP_CH_CLOSED);
  // Silence ends a channel.
  pipeCount[0] = pipeCount[1] = 0;
  coop_channel_init(&joiner, true, js, hp, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)0);
  coop_channel_init(&host, false, hs, NULL, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)1);
  coop_channel_begin(&joiner);
  assert(deliver(&host, 0, 1001, out, &size) == COOP_CH_DECIDE);
  // The host turns it away: the joiner hears why.
  assert(coop_channel_answer(&host, COOP_NOT_ALLOWED, 1002) == COOP_CH_CLOSED);
  assert(deliver(&joiner, 1, 1003, out, &size) == COOP_CH_CLOSED && joiner.code == COOP_NOT_ALLOWED);
  // A handshake nobody answers ends at COOP_HANDSHAKE_MS.
  pipeCount[0] = pipeCount[1] = 0;
  coop_channel_init(&joiner, true, js, hp, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)0);
  coop_channel_begin(&joiner);
  assert(coop_channel_tick(&joiner, 1000 + COOP_HANDSHAKE_MS + 1) == COOP_CH_CLOSED && joiner.code == COOP_TIMEOUT);
  // A joiner keyed to another host fails the handshake.
  pipeCount[0] = pipeCount[1] = 0;
  uint8_t other[32];
  coop_x25519_public(other, js);
  coop_channel_init(&joiner, true, js, other, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)0);
  coop_channel_init(&host, false, hs, NULL, COOP_PATH_INVITE, room, 1000, pipe_to, (void *)(intptr_t)1);
  coop_channel_begin(&joiner);
  assert(deliver(&host, 0, 1001, out, &size) == COOP_CH_CLOSED);
  pipeCount[0] = pipeCount[1] = 0;
}

/* ---- the cable's checks (no game: its driver alone) ---- */
static int sentType, sentSize, sentCount;
static uint8_t sentBody[16];
static void cable_out(void *user, int type, const uint8_t *body, int size) {
  (void)user;
  sentType = type, sentSize = size, sentCount++;
  memcpy(sentBody, body, (size_t)size);
}
static void test_cable(void) {
  uint8_t xfer[10] = {0, 0, 0, 1, 0x12, 0x34, 0, 0, 0x10, 0}, st[1] = {1}, clock[4] = {0, 0, 0x10, 1};
  // A child with no game on the link answers "nobody" at once, in order only.
  assert(pk_link_net_driver(false, cable_out, NULL));
  assert(pk_link_net_receive(PK_CABLE_XFER, xfer, 10));
  assert(sentType == PK_CABLE_REPLY && sentSize == 6 && !memcmp(sentBody, xfer, 4) && sentBody[4] == 0xFF &&
         sentBody[5] == 0xFF);
  assert(!pk_link_net_receive(PK_CABLE_XFER, xfer, 10));    // the same number again
  xfer[3] = 3;
  assert(!pk_link_net_receive(PK_CABLE_XFER, xfer, 10));    // one skipped
  xfer[3] = 2;
  assert(!pk_link_net_receive(PK_CABLE_XFER, xfer, 6));     // the wrong size (no frame)
  assert(!pk_link_net_receive(PK_CABLE_REPLY, xfer, 6));    // the parent's message on the child
  assert(pk_link_net_receive(PK_CABLE_CLOCK, clock, 4));    // the parent's clock, with no game here: nothing to hold
  assert(!pk_link_net_receive(PK_CABLE_CLOCK, clock, 3));
  assert(!pk_link_net_waiting());
  assert(pk_link_net_receive(PK_CABLE_STATE, st, 1));
  st[0] = 2;
  assert(!pk_link_net_receive(PK_CABLE_STATE, st, 1));
  assert(!pk_link_net_receive(0x0499, st, 1));               // anything else
  // A parent takes no XFER, no CLOCK, and no REPLY it didn't ask for.
  assert(pk_link_net_driver(true, cable_out, NULL));
  xfer[3] = 1;
  assert(!pk_link_net_receive(PK_CABLE_XFER, xfer, 10));
  assert(!pk_link_net_receive(PK_CABLE_CLOCK, clock, 4));
  assert(!pk_link_net_receive(PK_CABLE_REPLY, xfer, 6));
  pk_link_net_peer(true);
  assert(!pk_link_net_on_link() && !pk_link_net_peer_on_link() && !pk_link_net_waiting());
  pk_link_net_peer(false);
}

static void test_secret(void) {
  char tmpl[512];
  snprintf(tmpl, sizeof tmpl, "%s/online-link-XXXXXX", pocket_temp_root());
  char *dir = pocket_mkdtemp(tmpl);
  assert(dir);
  uint8_t a[32], b[32];
  assert(link_online_secret(dir, a) && link_online_secret(dir, b) && !memcmp(a, b, 32));
  char path[600];
  snprintf(path, sizeof path, "%s/coop/secret.key", dir);
  assert(pocket_file_size(path) == 32);
  // A file of the wrong size is replaced.
  FILE *f = fopen(path, "wb");
  fputs("short", f);
  fclose(f);
  assert(link_online_secret(dir, b) && memcmp(a, b, 32) && pocket_file_size(path) == 32);
  pocket_remove(path);
  snprintf(path, sizeof path, "%s/coop", dir);
  pocket_rmdir(path);
  pocket_rmdir(dir);
}

/* ---- through a real relay ---- */
static size_t next_message(struct coop_ws *ws, uint8_t *out, size_t cap, int ms) {
  double until = pocket_now_ms() + ms;
  for (;;) {
    unsigned seen = coop_ws_news();
    size_t n = coop_ws_next(ws, out, cap);
    if (n)
      return n;
    int code;
    if (coop_ws_state(ws, &code) == COOP_WS_CLOSED || pocket_now_ms() > until)
      return 0;
    coop_ws_wait(seen, 50);
  }
}
static bool wait_open(struct coop_ws *ws) {
  double until = pocket_now_ms() + 10000;
  int code;
  while (coop_ws_state(ws, &code) == COOP_WS_CONNECTING && pocket_now_ms() < until)
    coop_ws_wait(coop_ws_news(), 50);
  return coop_ws_state(ws, &code) == COOP_WS_OPEN;
}
static struct coop_ws *roomSock[2];
static bool room_pipe(void *user, const uint8_t *msg, size_t size) {
  static uint8_t b[COOP_MAX_APP_FRAME + 64];
  b[0] = 0x01;
  memcpy(b + 1, msg, size);
  return coop_ws_send(roomSock[(intptr_t)user], b, size + 1);
}
/* The next event of CH from its room socket (relay DATA), skipping PEER_JOINED (*JOINED set). */
static enum coop_channel_event room_event(int side, struct coop_channel *ch, uint8_t *out, size_t *size, bool *joined) {
  static uint8_t m[COOP_WS_MAX_MESSAGE];
  for (;;) {
    size_t n = next_message(roomSock[side], m, sizeof m, 8000);
    if (!n)
      return COOP_CH_CLOSED;
    if (m[0] == 0x10) {
      if (joined)
        *joined = true;
      continue;
    }
    if (m[0] != 0x01)
      continue;
    enum coop_channel_event e = coop_channel_receive(ch, m + 1, n - 1, (uint64_t)pocket_now_ms(), out, size);
    if (e != COOP_CH_NOTHING)
      return e;
  }
}
static int test_relay(const char *relay) {
  static uint8_t m[COOP_WS_MAX_MESSAGE], out[COOP_MAX_APP_FRAME + 1];
  uint8_t hs[32], js[32], hp[32], inviteSecret[16];
  char ticket[256], room[33], game[17] = "0123456789abcdef";
  assert(coop_random(hs, 32) && coop_random(js, 32) && coop_random(inviteSecret, 16));
  coop_x25519_public(hp, hs);
  coop_invite_room(inviteSecret, room);
  assert(coop_ticket_encode(hp, inviteSecret, ticket, sizeof ticket));
  // The host's lobby: HOST, then its code.
  struct coop_ws *lobby = coop_ws_open(relay, "/v1/lobby");
  assert(lobby && wait_open(lobby));
  size_t n = coop_lobby_host(m, sizeof m, false, ticket, game, "LINK PLAY");
  assert(coop_ws_send(lobby, m, n));
  struct coop_lobby_answer a;
  n = next_message(lobby, m, sizeof m, 8000);
  assert(n && coop_lobby_decode(m, n, &a) && a.kind == COOP_LOBBY_HOSTED);
  char code[7];
  assert(coop_code_normalize(a.text, code));
  fprintf(stderr, "relay: room code %s\n", a.text);
  // The joiner's lobby: a wrong code, then the right one.
  struct coop_ws *find = coop_ws_open(relay, "/v1/lobby");
  assert(find && wait_open(find));
  char wrong[7];
  snprintf(wrong, sizeof wrong, "%s", code);
  wrong[0] = wrong[0] == '2' ? '3' : '2';
  n = coop_lobby_find(m, sizeof m, wrong);
  assert(coop_ws_send(find, m, n));
  n = next_message(find, m, sizeof m, 8000);
  assert(n && coop_lobby_decode(m, n, &a) && a.kind == COOP_LOBBY_ERROR && a.reason == COOP_LOBBY_NOT_FOUND);
  n = coop_lobby_find(m, sizeof m, code);
  assert(coop_ws_send(find, m, n));
  n = next_message(find, m, sizeof m, 8000);
  assert(n && coop_lobby_decode(m, n, &a) && a.kind == COOP_LOBBY_FOUND);
  uint8_t peer[32], sec[16];
  bool has = false;
  assert(coop_ticket_decode(a.text, peer, sec, &has) && has && !memcmp(peer, hp, 32) && !memcmp(sec, inviteSecret, 16));
  coop_ws_close(find);
  // The invite room: the host waits in it, the joiner comes in and starts the handshake on PEER_JOINED.
  char path[64];
  snprintf(path, sizeof path, "/v1/rooms/%s", room);
  roomSock[0] = coop_ws_open(relay, path);
  assert(roomSock[0] && wait_open(roomSock[0]));
  roomSock[1] = coop_ws_open(relay, path);
  assert(roomSock[1] && wait_open(roomSock[1]));
  struct coop_channel host, joiner;
  uint64_t now = (uint64_t)pocket_now_ms();
  coop_channel_init(&host, false, hs, NULL, COOP_PATH_INVITE, room, now, room_pipe, (void *)(intptr_t)0);
  coop_channel_init(&joiner, true, js, peer, COOP_PATH_INVITE, room, now, room_pipe, (void *)(intptr_t)1);
  bool joined = false;
  for (int i = 0; i < 40 && !joined; i++) {
    n = next_message(roomSock[1], m, sizeof m, 250);
    joined = n == 1 && m[0] == 0x10;
  }
  assert(joined);
  coop_channel_begin(&joiner);
  size_t size = 0;
  assert(room_event(0, &host, out, &size, NULL) == COOP_CH_DECIDE);
  assert(coop_channel_answer(&host, 0, (uint64_t)pocket_now_ms()) == COOP_CH_OPENED);
  assert(room_event(1, &joiner, out, &size, NULL) == COOP_CH_OPENED);
  // A HELLO each way and a run of cable messages.
  struct coop_hello h;
  memset(&h, 0, sizeof h);
  h.protocol = COOP_LINK_PROTOCOL;
  snprintf(h.appVersion, sizeof h.appVersion, "test");
  uint8_t hb[512], f[600];
  n = coop_hello_encode(&h, hb, sizeof hb);
  size_t fl = coop_wire(COOP_MSG_HELLO, hb, n, f, sizeof f);
  assert(coop_channel_send(&joiner, f, fl));
  assert(room_event(0, &host, out, &size, NULL) == COOP_CH_FRAME && size == fl && !memcmp(out, f, fl));
  double t0 = pocket_now_ms();
  for (uint32_t seq = 1; seq <= 200; seq++) {
    uint8_t body[10] = {(uint8_t)(seq >> 24), (uint8_t)(seq >> 16), (uint8_t)(seq >> 8), (uint8_t)seq, 0x55, 0xAA,
                        0, 0, 0, (uint8_t)seq};
    fl = coop_wire(PK_CABLE_XFER, body, 10, f, sizeof f);
    assert(coop_channel_send(&host, f, fl));
    assert(room_event(1, &joiner, out, &size, NULL) == COOP_CH_FRAME && size == fl && !memcmp(out, f, fl));
    fl = coop_wire(PK_CABLE_REPLY, body, 6, f, sizeof f);
    assert(coop_channel_send(&joiner, f, fl));
    assert(room_event(0, &host, out, &size, NULL) == COOP_CH_FRAME && size == fl);
  }
  fprintf(stderr, "relay: 200 round trips in %.0f ms\n", pocket_now_ms() - t0);
  // The host leaves: the joiner hears it.
  coop_channel_close(&host, COOP_CLOSED);
  assert(room_event(1, &joiner, out, &size, NULL) == COOP_CH_CLOSED && joiner.code == COOP_CLOSED);
  coop_ws_close(roomSock[0]);
  coop_ws_close(roomSock[1]);
  // UNHOST: the code is gone.
  n = coop_lobby_unhost(m, sizeof m);
  assert(coop_ws_send(lobby, m, n));
  coop_ws_close(lobby);
  find = coop_ws_open(relay, "/v1/lobby");
  assert(find && wait_open(find));
  double until = pocket_now_ms() + 3000;
  bool gone = false;
  while (!gone && pocket_now_ms() < until) {
    n = coop_lobby_find(m, sizeof m, code);
    assert(coop_ws_send(find, m, n));
    n = next_message(find, m, sizeof m, 3000);
    gone = n && coop_lobby_decode(m, n, &a) && a.kind == COOP_LOBBY_ERROR;
  }
  assert(gone);
  coop_ws_close(find);
  // A relay that isn't there closes the socket rather than hanging.
  struct coop_ws *none = coop_ws_open("http://127.0.0.1:9", "/v1/lobby");
  assert(none && !wait_open(none));
  coop_ws_close(none);
  return 0;
}

int main(void) {
  test_hashes();
  test_x25519();
  test_gcm();
  test_noise_vectors();
  test_wire();
  test_gen3_trainer();
  test_channel();
  test_cable();
  test_secret();
  const char *relay = getenv("POCKET_COOP_RELAY");
  if (relay && *relay) {
    test_relay(relay);
    printf("online link: ok, relay %s too\n", relay);
  } else {
    printf("online link: ok (no POCKET_COOP_RELAY: the relay part skipped)\n");
  }
  return 0;
}
