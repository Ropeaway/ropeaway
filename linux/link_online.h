/* GPL-3.0, see ../NOTICE. LINK PLAY > ONLINE's session: the co-op relay's lobby (a room code), its invite room, the
 * Noise channel and the HELLOs, as the app's co-op link speaks them (coop_wire.h, coop_noise.h), then the cable's
 * messages (the app's pk_link_net.c) both ways. One session at a time, polled from one thread; nothing blocks.
 *
 * The host opens a room on the relay and gets a code; the joiner types it, the lobby hands over the host's invite
 * (its public key and the room's secret, never an address), and the two meet in the invite room. The joiner's HELLO
 * is all the host takes before it says yes (eight small messages at most, as the app's pending peers), and the host's
 * player answers ACCEPT or DENY before anything else is sent. */
#ifndef LINK_ONLINE_H
#define LINK_ONLINE_H
#include "coop_wire.h"
#include <stdbool.h>
#include <stdint.h>

enum link_online_step {
  LO_IDLE,
  LO_CONNECTING,  /* the lobby socket is opening */
  LO_HOSTING,     /* host: asked for a code */
  LO_WAITING,     /* host: the code is up; nobody has come yet */
  LO_FINDING,     /* joiner: looking the code up */
  LO_DIALING,     /* joiner: in the room, the handshake under way */
  LO_HELLO,       /* the channel is open; HELLOs on their way */
  LO_ASK,         /* host: someone wants in (link_online_partner): link_online_answer */
  LO_WAIT_ACCEPT, /* joiner: the host's player is deciding */
  LO_LINKED,      /* the games are joined */
  LO_ENDED,       /* link_online_why says why */
};

enum link_online_why {
  LOW_NONE,
  LOW_NETWORK,   /* the relay couldn't be reached or the connection dropped */
  LOW_NOT_FOUND, /* no room has that code */
  LOW_LIMIT,     /* the relay's limits (too many tries, too many rooms) */
  LOW_DENIED,    /* the host said no */
  LOW_VERSION,   /* the other side speaks another version, or is in co-op, not LINK PLAY */
  LOW_SAME_SAVE, /* the other side plays this very save (a copy of it) */
  LOW_LEFT,      /* the other player left */
  LOW_TIMEOUT,   /* nobody answered in time */
  LOW_ERROR,     /* something out of place came over the link */
};

/* Who this side is: what goes in its HELLO. */
struct link_online_me {
  char version[33];
  uint8_t romSha1[20];
  uint16_t trainerId, secretId;
  uint8_t name[8];
  bool female;
};

/* Hosting / joining with this device's 32-byte co-op key (DATA/coop/secret.key) on RELAY ("https://host[:port]").
 * Both set the cable up (pk_link_net_driver) for the game the caller opens once LINKED. False if one can't start. */
bool link_online_host(const char *relay, const uint8_t secret[32], const struct link_online_me *me, uint64_t now);
bool link_online_join(const char *relay, const uint8_t secret[32], const struct link_online_me *me, const char *code,
                      uint64_t now);

/* Reads every socket, moves the session on, ticks the channel and sends what's due. NOW: milliseconds. */
void link_online_poll(uint64_t now);
enum link_online_step link_online_step(void);
enum link_online_why link_online_why(void);
bool link_online_is_host(void);
/* The room code as shown ("K7Q-4MX"), "" before there is one. */
const char *link_online_code(void);
/* The other player's HELLO, once it came (LO_ASK, LO_WAIT_ACCEPT on, LO_LINKED), else NULL. */
const struct coop_hello *link_online_partner(void);
/* The host's player's answer at LO_ASK. */
void link_online_answer(bool accept, uint64_t now);
/* Tells the other side (once linked) and closes everything; the session is idle after. */
void link_online_leave(void);
/* The cable's driver (pk_link_net_driver's) for pk_link_open_cable, once hosting or joining. */
struct GBASIODriver *link_online_cable(void);
/* Cable messages sent / received, for the screen. */
uint32_t link_online_sent(void);
uint32_t link_online_received(void);

/* The co-op key: DATA's coop/secret.key, made (32 random bytes) the first time. False if it can't be read or made. */
bool link_online_secret(const char *root, uint8_t out[32]);

#endif
