/* GPL-3.0, see ../NOTICE. The co-op link's messages in C, for LINK PLAY > ONLINE: the app's CoopTicket, CoopKeys'
 * invite room, CoopLobbyWire (the relay's /v1/lobby) and CoopWire's framing and HELLO, byte for byte. Change them
 * together. Every decoder takes untrusted bytes and refuses anything out of shape. */
#ifndef COOP_WIRE_H
#define COOP_WIRE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* CoopWire: a u16 big-endian type, then the payload. 1..0xFF are the link's own. */
enum {
  COOP_MSG_HELLO = 1,
  COOP_MSG_PAIR_ACCEPT = 2,
  COOP_MSG_PAIR_DENY = 3,
  COOP_MSG_BYE = 4,
  /* LINK PLAY > ONLINE (0x0400-0x04FF): the host lets the joiner in; the cable's own are pk_link_net.h's. */
  COOP_MSG_LINK_ACCEPT = 0x0401,
};
/* The HELLO protocol of a LINK PLAY session; the app's co-op pairing speaks 1 (COOP_PROTOCOL), so each side tells the
 * other it's the wrong kind of session (a BYE with COOP_VERSION) instead of pairing with it. */
#define COOP_LINK_PROTOCOL 0x4C01

/* TYPE and PAYLOAD as one frame into OUT; its length, 0 if it doesn't fit. */
size_t coop_wire(int type, const uint8_t *payload, size_t size, uint8_t *out, size_t cap);
/* A frame's type (0 for one shorter than 2 bytes or of type 0) and its payload. */
int coop_wire_type(const uint8_t *frame, size_t size, const uint8_t **payload, size_t *payloadSize);

/* CoopTicket without addresses (what the lobby hands out): "pdco" + base32 of version 1, the key, the flags and the
 * invite secret when given, 0 addresses. False if it doesn't fit in CAP. */
bool coop_ticket_encode(const uint8_t peer[32], const uint8_t *secret, char *out, size_t cap);
/* PEER and (when *HAS_SECRET) SECRET from a ticket; any addresses are checked and dropped (a link session goes
 * through the relay only). False for anything malformed. */
bool coop_ticket_decode(const char *ticket, uint8_t peer[32], uint8_t secret[16], bool *hasSecret);
/* CoopInvite.isTicket: "pdco" and 56 to 205 base32 characters. */
bool coop_is_ticket(const char *s);
/* The invite room: the first 16 bytes of HMAC-SHA256(secret, "pokedaisy coop invite") as 32 lower-case hex digits. */
void coop_invite_room(const uint8_t secret[16], char out[33]);

/* The lobby. */
enum {
  COOP_LOBBY_HOST = 0x20,
  COOP_LOBBY_UNHOST = 0x21,
  COOP_LOBBY_FIND = 0x22,
  COOP_LOBBY_LIST = 0x23,
  COOP_LOBBY_HOSTED = 0x30,
  COOP_LOBBY_FOUND = 0x31,
  COOP_LOBBY_ROOMS = 0x32,
  COOP_LOBBY_ERROR = 0x3F,
};
enum { COOP_LOBBY_NOT_FOUND = 1, COOP_LOBBY_BAD_REQUEST = 2, COOP_LOBBY_LIMIT = 3, COOP_LOBBY_FULL = 4 };
#define COOP_CODE_ALPHABET "23456789ABCDEFGHJKMNPQRSTVWXYZ"
size_t coop_lobby_host(uint8_t *out, size_t cap, bool listed, const char *invite, const char *game, const char *name);
size_t coop_lobby_find(uint8_t *out, size_t cap, const char *code);
size_t coop_lobby_unhost(uint8_t *out, size_t cap);
struct coop_lobby_answer {
  int kind;       /* HOSTED, FOUND, ROOMS or ERROR */
  char text[256]; /* HOSTED's code, FOUND's invite */
  int request, reason;
};
bool coop_lobby_decode(const uint8_t *b, size_t size, struct coop_lobby_answer *a);
/* What a player typed ("k7q 4mx", "K7Q-4MX") as a code, or false. */
bool coop_code_normalize(const char *text, char out[7]);
/* A code as shown: "K7Q-4MX". */
void coop_code_show(const char *code, char out[8]);
/* The lobby's game key: the ROM's SHA-1, its first 16 hex digits. */
void coop_game_key(const uint8_t sha1[20], char out[17]);

/* CoopHello: u16 protocol, u8 version length (1..32, [0-9A-Za-z.+-]), the version, 20 bytes ROM SHA-1, u16 trainer
 * id, u16 secret id, 8 name bytes, u8 female (0 / 1), u16 ticket length (0..2,048), the ticket. Nothing after. */
struct coop_hello {
  int protocol;
  char appVersion[33];
  uint8_t romSha1[20];
  uint16_t trainerId, secretId;
  uint8_t name[8];
  bool female;
  char ticket[256]; /* "" for none */
};
size_t coop_hello_encode(const struct coop_hello *h, uint8_t *out, size_t cap);
bool coop_hello_decode(const uint8_t *b, size_t size, struct coop_hello *h);
/* The save a HELLO names, as CoopSaveId: the same trainer id, secret id and name (all zero: unknown). */
bool coop_hello_same_save(const struct coop_hello *a, const struct coop_hello *b);

/* A trainer's name in Gen 3's character set, as plain text for the screen: letters, digits and a few marks; anything
 * else '?'; at most 7 characters. */
void coop_gen3_name(const uint8_t name[8], char out[9]);

/* The save's trainer from a Gen 3 battery save (the newer of its two copies, section 0): false when it isn't one. */
bool coop_gen3_save_trainer(const uint8_t *save, size_t size, uint16_t *trainerId, uint16_t *secretId,
                            uint8_t name[8], bool *female);

#endif
