/* GPL-3.0, see ../NOTICE. The co-op channel (coop_noise.h): CoopNoise.kt and CoopChannel.kt in C. */
#include "coop_noise.h"
#include "coop_crypto.h"
#include <string.h>

#define TAG 16
static const char PROTOCOL[] = "Noise_IK_25519_AESGCM_SHA256";
static const char PROLOGUE_TEXT[] = "PokeDaisy co-op 1";
enum { TRANSPORT_VERSION = 1, KIND_DATA = 0, KIND_PING = 1, KIND_CLOSE = 2 };

static void nonce_of(uint64_t n, uint8_t iv[12]) {
  memset(iv, 0, 4);
  for (int i = 0; i < 8; i++)
    iv[4 + i] = (uint8_t)(n >> (56 - 8 * i));
}

bool coop_cipher_seal(struct coop_cipher *c, const uint8_t *in, size_t size, uint8_t *out) {
  if (c->n == UINT64_MAX >> 1)
    return false; // the app's CoopCipher stops at 2^63 too
  uint8_t iv[12];
  nonce_of(c->n, iv);
  coop_aes_gcm_seal(c->key, iv, NULL, 0, in, size, out);
  c->n++;
  return true;
}

bool coop_cipher_open(struct coop_cipher *c, const uint8_t *in, size_t size, uint8_t *out) {
  if (c->n == UINT64_MAX >> 1)
    return false;
  uint8_t iv[12];
  nonce_of(c->n, iv);
  if (!coop_aes_gcm_open(c->key, iv, NULL, 0, in, size, out))
    return false;
  c->n++;
  return true;
}

/* ---- Noise IK ---- */

static void mix_hash(struct coop_noise *x, const uint8_t *data, size_t size) {
  struct coop_sha256 s;
  coop_sha256_init(&s);
  coop_sha256_add(&s, x->h, 32);
  coop_sha256_add(&s, data, size);
  coop_sha256_done(&s, x->h);
}

/* The spec's HKDF with two outputs. */
static void hkdf2(const uint8_t ck[32], const uint8_t *input, size_t size, uint8_t o1[32], uint8_t o2[32]) {
  uint8_t temp[32], buf[33];
  coop_hmac_sha256(ck, 32, input, size, temp);
  buf[0] = 1;
  coop_hmac_sha256(temp, 32, buf, 1, o1);
  memcpy(buf, o1, 32);
  buf[32] = 2;
  coop_hmac_sha256(temp, 32, buf, 33, o2);
  coop_wipe(temp, sizeof temp);
  coop_wipe(buf, sizeof buf);
}

static void mix_key(struct coop_noise *x, const uint8_t dh[32]) {
  uint8_t ck[32], k[32];
  hkdf2(x->ck, dh, 32, ck, k);
  memcpy(x->ck, ck, 32);
  memcpy(x->k, k, 32);
  x->hasK = true;
  x->n = 0;
  coop_wipe(ck, sizeof ck);
  coop_wipe(k, sizeof k);
}

/* DH into a mix_key; false for an all-zero result (a low-order key). */
static bool mix_dh(struct coop_noise *x, const uint8_t secret[32], const uint8_t pub[32]) {
  uint8_t shared[32];
  bool ok = coop_x25519(shared, secret, pub);
  if (ok)
    mix_key(x, shared);
  coop_wipe(shared, sizeof shared);
  return ok;
}

static size_t encrypt_and_hash(struct coop_noise *x, const uint8_t *plain, size_t size, uint8_t *out) {
  size_t n = size;
  if (x->hasK) {
    uint8_t iv[12];
    nonce_of(x->n++, iv);
    coop_aes_gcm_seal(x->k, iv, x->h, 32, plain, size, out);
    n += TAG;
  } else {
    memmove(out, plain, size);
  }
  mix_hash(x, out, n);
  return n;
}

static bool decrypt_and_hash(struct coop_noise *x, const uint8_t *sealed, size_t size, uint8_t *out) {
  if (x->hasK) {
    uint8_t iv[12];
    nonce_of(x->n, iv);
    if (size < TAG || !coop_aes_gcm_open(x->k, iv, x->h, 32, sealed, size, out))
      return false;
    x->n++;
  } else {
    memmove(out, sealed, size);
  }
  mix_hash(x, sealed, size);
  return true;
}

void coop_noise_init(struct coop_noise *x, bool initiator, const uint8_t s[32], const uint8_t *rs,
                     const uint8_t *prologue, size_t prologueSize, const uint8_t *fixedE) {
  memset(x, 0, sizeof *x);
  x->initiator = initiator;
  memcpy(x->s, s, 32);
  coop_x25519_public(x->sPub, s);
  if (rs) {
    memcpy(x->rs, rs, 32);
    x->hasRs = true;
  }
  if (fixedE) {
    memcpy(x->e, fixedE, 32);
    x->fixedE = true;
  }
  memcpy(x->h, PROTOCOL, sizeof PROTOCOL - 1); // 28 bytes: zero-padded to the hash length
  memcpy(x->ck, x->h, 32);
  mix_hash(x, prologue, prologueSize);
  // The pre-message `<- s`: both sides know the responder's static key.
  mix_hash(x, initiator ? x->rs : x->sPub, 32);
}

bool coop_noise_done(const struct coop_noise *x) { return x->step == 2 && !x->failed; }

int coop_noise_write(struct coop_noise *x, const uint8_t *payload, size_t size, uint8_t *out, size_t cap) {
  if (x->failed || x->step != (x->initiator ? 0 : 1))
    return -1;
  size_t need = 32 + (x->initiator ? 32 + TAG : 0) + size + TAG;
  if (cap < need || (x->initiator && !x->hasRs))
    return -1;
  if (!x->fixedE && !coop_random(x->e, 32)) {
    x->failed = true;
    return -1;
  }
  coop_x25519_public(x->ePub, x->e);
  size_t at = 0;
  memcpy(out, x->ePub, 32);
  at += 32;
  mix_hash(x, x->ePub, 32);
  bool ok;
  if (x->initiator) {
    ok = mix_dh(x, x->e, x->rs); // es
    if (ok) {
      at += encrypt_and_hash(x, x->sPub, 32, out + at);
      ok = mix_dh(x, x->s, x->rs); // ss
    }
  } else {
    ok = mix_dh(x, x->e, x->re) && mix_dh(x, x->e, x->rs); // ee, se
  }
  if (!ok) {
    x->failed = true;
    return -1;
  }
  at += encrypt_and_hash(x, payload, size, out + at);
  x->step++;
  return (int)at;
}

int coop_noise_read(struct coop_noise *x, const uint8_t *m, size_t size, uint8_t *out, size_t cap) {
  if (x->failed || x->step != (x->initiator ? 1 : 0))
    return -1;
  size_t min = x->initiator ? 32 + TAG : 32 + 32 + TAG + TAG;
  if (size < min || size - min > cap) {
    x->failed = true;
    return -1;
  }
  memcpy(x->re, m, 32);
  mix_hash(x, x->re, 32);
  size_t at = 32;
  bool ok;
  if (x->initiator) {
    ok = mix_dh(x, x->e, x->re) && mix_dh(x, x->s, x->re); // ee, se
  } else {
    uint8_t staticPub[32 + TAG]; // room for it sealed, though es always gives a key first
    ok = mix_dh(x, x->s, x->re) && decrypt_and_hash(x, m + at, 32 + TAG, staticPub); // es, s
    if (ok) {
      at += 32 + TAG;
      memcpy(x->rs, staticPub, 32);
      x->hasRs = true;
      ok = mix_dh(x, x->s, x->rs); // ss
    }
  }
  if (!ok || !decrypt_and_hash(x, m + at, size - at, out)) {
    x->failed = true;
    return -1;
  }
  x->step++;
  return (int)(size - at - TAG);
}

void coop_noise_split(struct coop_noise *x, struct coop_cipher *send, struct coop_cipher *receive) {
  uint8_t k1[32], k2[32];
  hkdf2(x->ck, NULL, 0, k1, k2);
  memcpy(send->key, x->initiator ? k1 : k2, 32);
  memcpy(receive->key, x->initiator ? k2 : k1, 32);
  send->n = receive->n = 0;
  coop_wipe(k1, sizeof k1);
  coop_wipe(k2, sizeof k2);
  // The handshake's secrets aren't needed any more.
  coop_wipe(x->e, 32);
  coop_wipe(x->k, 32);
  coop_wipe(x->ck, 32);
}

size_t coop_prologue(int path, const char *room, uint8_t out[64]) {
  size_t n = sizeof PROLOGUE_TEXT - 1;
  memcpy(out, PROLOGUE_TEXT, n);
  out[n++] = (uint8_t)path;
  if (path != COOP_PATH_TCP && room && strlen(room) == 32) {
    memcpy(out + n, room, 32);
    n += 32;
  }
  return n;
}

/* ---- the channel ---- */

/* Big enough for any sealed message the channel makes or takes: a whole app frame, its kind byte and the tag. */
#define SEALED_MAX (COOP_MAX_APP_FRAME + 1 + TAG)

void coop_channel_init(struct coop_channel *ch, bool initiator, const uint8_t secret[32], const uint8_t *remote,
                       int path, const char *room, uint64_t now, bool (*pipe)(void *, const uint8_t *, size_t),
                       void *user) {
  memset(ch, 0, sizeof *ch);
  uint8_t prologue[64];
  size_t n = coop_prologue(path, room, prologue);
  coop_noise_init(&ch->noise, initiator, secret, remote, prologue, n, NULL);
  ch->initiator = initiator;
  ch->startedAt = now;
  ch->pipe = pipe;
  ch->user = user;
}

static void tell_peer(struct coop_channel *ch, int code) {
  if (!ch->open)
    return;
  uint8_t plain[2] = {KIND_CLOSE, (uint8_t)code}, sealed[2 + TAG];
  if (coop_cipher_seal(&ch->tx, plain, 2, sealed))
    ch->pipe(ch->user, sealed, sizeof sealed);
}

static enum coop_channel_event fail(struct coop_channel *ch, int code, bool beforeOpen, bool tell) {
  if (tell)
    tell_peer(ch, code);
  ch->done = true;
  ch->code = code;
  ch->beforeOpen = beforeOpen;
  ch->open = false;
  return COOP_CH_CLOSED;
}

static void finish(struct coop_channel *ch, uint64_t now) {
  coop_noise_split(&ch->noise, &ch->tx, &ch->rx);
  memcpy(ch->remote, ch->noise.rs, 32);
  ch->open = true;
  ch->lastReceived = ch->lastPing = now;
}

void coop_channel_begin(struct coop_channel *ch) {
  if (ch->done || !ch->initiator || ch->began)
    return;
  ch->began = true;
  uint8_t payload[2] = {0, TRANSPORT_VERSION}, msg[256];
  int n = coop_noise_write(&ch->noise, payload, 2, msg, sizeof msg);
  if (n > 0)
    ch->pipe(ch->user, msg, (size_t)n);
}

/* Message 2 with a refusal STATUS, then the channel ends. */
static enum coop_channel_event refuse(struct coop_channel *ch, int status) {
  uint8_t payload[1] = {(uint8_t)status}, msg[128];
  int n = coop_noise_write(&ch->noise, payload, 1, msg, sizeof msg);
  if (n > 0)
    ch->pipe(ch->user, msg, (size_t)n);
  return fail(ch, status, true, false);
}

enum coop_channel_event coop_channel_answer(struct coop_channel *ch, int status, uint64_t now) {
  if (ch->done || !ch->deciding)
    return COOP_CH_NOTHING;
  ch->deciding = false;
  if (status != 0)
    return refuse(ch, status);
  uint8_t payload[1] = {0}, msg[128];
  int n = coop_noise_write(&ch->noise, payload, 1, msg, sizeof msg);
  if (n <= 0)
    return fail(ch, COOP_ERROR, true, false);
  ch->pipe(ch->user, msg, (size_t)n);
  finish(ch, now);
  return COOP_CH_OPENED;
}

enum coop_channel_event coop_channel_receive(struct coop_channel *ch, const uint8_t *msg, size_t size, uint64_t now,
                                             uint8_t *out, size_t *outSize) {
  if (ch->done)
    return COOP_CH_NOTHING;
  uint8_t payload[64];
  if (ch->open) {
    if (size < 1 + TAG || size > SEALED_MAX)
      return fail(ch, COOP_ERROR, false, true);
    // The plaintext goes straight into OUT (kind byte included), then the body moves down by one.
    if (!coop_cipher_open(&ch->rx, msg, size, out))
      return fail(ch, COOP_ERROR, false, true);
    size_t plain = size - TAG;
    ch->lastReceived = now;
    switch (out[0]) {
    case KIND_DATA:
      if (plain == 1)
        return fail(ch, COOP_ERROR, false, true);
      memmove(out, out + 1, plain - 1);
      *outSize = plain - 1;
      return COOP_CH_FRAME;
    case KIND_PING:
      return plain == 1 ? COOP_CH_NOTHING : fail(ch, COOP_ERROR, false, true);
    case KIND_CLOSE:
      return plain == 2 ? fail(ch, out[1], false, false) : fail(ch, COOP_ERROR, false, true);
    default:
      return fail(ch, COOP_ERROR, false, true);
    }
  }
  if (ch->initiator) {
    if (!ch->began)
      return COOP_CH_NOTHING;
    int n = coop_noise_read(&ch->noise, msg, size, payload, sizeof payload);
    if (n < 0)
      return fail(ch, COOP_ERROR, true, false);
    int status = n == 1 ? payload[0] : COOP_ERROR;
    if (status != 0)
      return fail(ch, status, true, false);
    finish(ch, now);
    return COOP_CH_OPENED;
  }
  if (ch->deciding)
    return COOP_CH_NOTHING;
  int n = coop_noise_read(&ch->noise, msg, size, payload, sizeof payload);
  if (n < 0)
    return fail(ch, COOP_ERROR, true, false);
  int version = n == 2 ? payload[0] << 8 | payload[1] : -1;
  if (version != TRANSPORT_VERSION)
    return refuse(ch, COOP_VERSION);
  memcpy(ch->remote, ch->noise.rs, 32);
  ch->deciding = true;
  return COOP_CH_DECIDE;
}

bool coop_channel_send(struct coop_channel *ch, const uint8_t *frame, size_t size) {
  static uint8_t plain[COOP_MAX_APP_FRAME + 1], sealed[SEALED_MAX];
  if (ch->done || !ch->open || size < 1 || size > COOP_MAX_APP_FRAME)
    return false;
  plain[0] = KIND_DATA;
  memcpy(plain + 1, frame, size);
  if (!coop_cipher_seal(&ch->tx, plain, size + 1, sealed))
    return false;
  return ch->pipe(ch->user, sealed, size + 1 + TAG);
}

enum coop_channel_event coop_channel_tick(struct coop_channel *ch, uint64_t now) {
  if (ch->done)
    return COOP_CH_NOTHING;
  if (!ch->open) {
    if (!ch->deciding && now - ch->startedAt >= COOP_HANDSHAKE_MS)
      return fail(ch, COOP_TIMEOUT, true, true);
  } else if (now - ch->lastReceived >= COOP_IDLE_MS) {
    return fail(ch, COOP_TIMEOUT, false, true);
  } else if (now - ch->lastPing >= COOP_PING_MS) {
    ch->lastPing = now;
    uint8_t plain[1] = {KIND_PING}, sealed[1 + TAG];
    if (coop_cipher_seal(&ch->tx, plain, 1, sealed))
      ch->pipe(ch->user, sealed, sizeof sealed);
  }
  return COOP_CH_NOTHING;
}

void coop_channel_close(struct coop_channel *ch, int code) {
  if (ch->done)
    return;
  tell_peer(ch, code);
  ch->done = true;
  ch->open = false;
  ch->code = code;
}
