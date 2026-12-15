/* GPL-3.0, see ../NOTICE. The co-op link's channel in C, for LINK PLAY > ONLINE: the app's CoopNoise and CoopChannel
 * (app/src/main/kotlin/.../companion/coop/) message for message, so a desktop and a phone speak the same bytes.
 * Noise_IK_25519_AESGCM_SHA256 (Noise revision 34), then sealed DATA / PING / CLOSE. Change them together. */
#ifndef COOP_NOISE_H
#define COOP_NOISE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* CoopFrames: the reason codes a channel closes with (and a BYE carries). */
enum {
  COOP_CLOSED = 0,
  COOP_TIMEOUT = 1,
  COOP_DENIED = 2,
  COOP_VERSION = 3,
  COOP_NOT_ALLOWED = 4,
  COOP_OVERFLOW = 5,
  COOP_ERROR = 6,
  COOP_PENDING_EXPIRED = 7,
  COOP_DUPLICATE = 8,
};

/* CoopChannel's paths: the prologue's path byte. */
enum { COOP_PATH_INVITE = 0, COOP_PATH_PAIR = 1, COOP_PATH_TCP = 2 };

#define COOP_MAX_APP_FRAME 65536
#define COOP_HANDSHAKE_MS 5000
#define COOP_PING_MS 5000
#define COOP_IDLE_MS 20000

/* One direction after the handshake: AES-256-GCM, the nonce 4 zero bytes and a big-endian counter. */
struct coop_cipher {
  uint8_t key[32];
  uint64_t n;
};
/* IN sealed into OUT (SIZE + 16 bytes); false once the counter is spent. */
bool coop_cipher_seal(struct coop_cipher *c, const uint8_t *in, size_t size, uint8_t *out);
/* OUT gets SIZE - 16 bytes; false (and the counter kept) when IN doesn't authenticate. */
bool coop_cipher_open(struct coop_cipher *c, const uint8_t *in, size_t size, uint8_t *out);

struct coop_noise {
  bool initiator, hasRs, hasK, failed;
  int step;
  uint8_t s[32], sPub[32], rs[32], e[32], ePub[32], re[32];
  uint8_t ck[32], h[32], k[32];
  uint64_t n;
  bool fixedE;
};
/* RS: the responder's static public key (the initiator's only); FIXED_E: a test's ephemeral secret, else NULL. */
void coop_noise_init(struct coop_noise *x, bool initiator, const uint8_t s[32], const uint8_t *rs,
                     const uint8_t *prologue, size_t prologueSize, const uint8_t *fixedE);
/* The next handshake message carrying PAYLOAD into OUT; its length, or -1 (not this side's turn, no room, a bad key). */
int coop_noise_write(struct coop_noise *x, const uint8_t *payload, size_t size, uint8_t *out, size_t cap);
/* The peer's handshake message: its payload's length in OUT, or -1 (the handshake is then dead). */
int coop_noise_read(struct coop_noise *x, const uint8_t *msg, size_t size, uint8_t *out, size_t cap);
bool coop_noise_done(const struct coop_noise *x);
/* This side's (send, receive) ciphers, once the handshake is done. */
void coop_noise_split(struct coop_noise *x, struct coop_cipher *send, struct coop_cipher *receive);

/* The prologue: "PokeDaisy co-op 1", the path byte and (relay rooms) the room id's 32 characters; its length. */
size_t coop_prologue(int path, const char *room, uint8_t out[64]);

/* A channel over a pipe that carries whole messages (a relay room). Poll-driven: the owner passes each message in
 * and ticks it; NOW is any millisecond clock. Nothing here blocks or keeps a pointer it was handed. */
enum coop_channel_event {
  COOP_CH_NOTHING,
  COOP_CH_DECIDE,  /* responder: message 1 read; call coop_channel_answer (remote is known) */
  COOP_CH_OPENED,  /* the handshake finished */
  COOP_CH_FRAME,   /* an app frame is in the caller's buffer */
  COOP_CH_CLOSED,  /* it ended: code, beforeOpen */
};
struct coop_channel {
  bool initiator, began, open, done, deciding, beforeOpen;
  int code;
  struct coop_noise noise;
  struct coop_cipher tx, rx;
  uint64_t startedAt, lastReceived, lastPing;
  uint8_t remote[32];
  /* Delivers one message to the peer (only queues it). */
  bool (*pipe)(void *user, const uint8_t *msg, size_t size);
  void *user;
};
void coop_channel_init(struct coop_channel *ch, bool initiator, const uint8_t secret[32], const uint8_t *remote,
                       int path, const char *room, uint64_t now, bool (*pipe)(void *, const uint8_t *, size_t),
                       void *user);
/* The initiator's message 1 (once). */
void coop_channel_begin(struct coop_channel *ch);
/* One message from the pipe. FRAME copies the app frame into OUT (room for COOP_MAX_APP_FRAME + 1 bytes: the
 * plaintext's kind byte lands there first) and sets *SIZE. */
enum coop_channel_event coop_channel_receive(struct coop_channel *ch, const uint8_t *msg, size_t size, uint64_t now,
                                             uint8_t *out, size_t *outSize);
/* The responder's answer to message 1: 0 lets it in (OPENED), a reason code refuses it (CLOSED). */
enum coop_channel_event coop_channel_answer(struct coop_channel *ch, int status, uint64_t now);
/* An app frame (1..COOP_MAX_APP_FRAME bytes) to the peer; false unless open. */
bool coop_channel_send(struct coop_channel *ch, const uint8_t *frame, size_t size);
/* Pings, and closes a silent session (TIMEOUT) or a handshake that drags on. */
enum coop_channel_event coop_channel_tick(struct coop_channel *ch, uint64_t now);
/* Closes with CODE, telling the peer when open. */
void coop_channel_close(struct coop_channel *ch, int code);

#endif
