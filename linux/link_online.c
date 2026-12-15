/* GPL-3.0, see ../NOTICE. LINK PLAY > ONLINE's session (link_online.h). */
#include "link_online.h"
#include "../app/src/main/cpp/pk_link_net.h"
#include "coop_crypto.h"
#include "coop_noise.h"
#include "coop_ws.h"
#include "pocket_os.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Relay message kinds in a room (byte 0). */
enum { RELAY_DATA = 0x01, RELAY_PEER_JOINED = 0x10, RELAY_PEER_LEFT = 0x11 };

/* As the app's pending peers: before its HELLO checks out a joiner may send 8 frames of 2,048 bytes, in 60 s. */
#define PENDING_FRAMES 8
#define PENDING_BYTES 2048
#define PENDING_MS 60000
/* The joiner waits this long for the host's player to answer. */
#define ACCEPT_MS 120000
/* What reaches the relay per second, under its 500 a socket (MAX_MESSAGES_PER_SEC), pings included. */
#define SEND_RATE 400
#define SEND_BURST 40

static struct {
  enum link_online_step step;
  enum link_online_why why;
  bool host;
  char relay[300];
  uint8_t secret[32], pub[32];
  struct link_online_me me;
  struct coop_ws *lobby, *room;
  bool lobbyAsked;
  char code[7], shown[8];
  uint8_t inviteSecret[16];
  char roomId[33];
  uint8_t hostKey[32]; /* joiner: the host's key from the invite */
  bool haveChannel;
  struct coop_channel ch;
  struct coop_hello partner;
  bool havePartner;
  int pendingFrames;
  uint64_t since; /* when the current step began */
  uint32_t sent, received;
  /* Cable frames waiting for the send rate. */
  struct {
    uint8_t data[16];
    uint8_t size;
  } out[256];
  int outHead, outCount;
  double tokens;
  uint64_t tokenTime;
} s;

static struct GBASIODriver *cable;
static uint8_t *frame;   /* COOP_MAX_APP_FRAME + 1: a channel's plaintext */
static uint8_t *message; /* COOP_WS_MAX_MESSAGE: one socket message */

static bool buffers(void) {
  if (!frame)
    frame = malloc(COOP_MAX_APP_FRAME + 1);
  if (!message)
    message = malloc(COOP_WS_MAX_MESSAGE);
  return frame && message;
}

/* The channel's pipe: one Noise message into the room as relay DATA. */
static bool room_pipe(void *user, const uint8_t *msg, size_t size) {
  (void)user;
  static uint8_t buf[COOP_MAX_APP_FRAME + 64];
  if (!s.room || size + 1 > sizeof buf)
    return false;
  buf[0] = RELAY_DATA;
  memcpy(buf + 1, msg, size);
  return coop_ws_send(s.room, buf, size + 1);
}

static bool send_frame(int type, const uint8_t *payload, size_t size) {
  static uint8_t buf[4096];
  size_t n = coop_wire(type, payload, size, buf, sizeof buf);
  return n && s.haveChannel && coop_channel_send(&s.ch, buf, n);
}

static void close_sockets(void) {
  coop_ws_close(s.lobby);
  coop_ws_close(s.room);
  s.lobby = s.room = NULL;
}

static void end(enum link_online_why why) {
  if (s.step == LO_ENDED || s.step == LO_IDLE)
    return;
  if (s.haveChannel)
    coop_channel_close(&s.ch, why == LOW_LEFT ? COOP_CLOSED : COOP_ERROR);
  s.haveChannel = false;
  close_sockets();
  pk_link_net_peer(false);
  s.step = LO_ENDED;
  s.why = why;
}

static void flush_cable(uint64_t now);
/* The cable's messages go out at most SEND_RATE a second; the parent's game simply waits a little longer. */
static void cable_send(void *user, int type, const uint8_t *body, int size) {
  (void)user;
  if (s.step != LO_LINKED || size < 0 || size + 2 > (int)sizeof s.out[0].data)
    return;
  if (type == PK_CABLE_CLOCK && s.outCount) {
    // A parent running ahead of the send rate: only its latest frame matters, in place of one still waiting.
    int last = (s.outHead + s.outCount - 1) % (int)(sizeof s.out / sizeof *s.out);
    if (s.out[last].data[0] == (PK_CABLE_CLOCK >> 8) && s.out[last].data[1] == (PK_CABLE_CLOCK & 0xFF)) {
      s.out[last].size = (uint8_t)coop_wire(type, body, (size_t)size, s.out[last].data, sizeof s.out[last].data);
      return;
    }
  }
  if (s.outCount == (int)(sizeof s.out / sizeof *s.out)) {
    end(LOW_ERROR); // the cable never has more than a couple out; this many means something's stuck
    return;
  }
  int at = (s.outHead + s.outCount++) % (int)(sizeof s.out / sizeof *s.out);
  s.out[at].size = (uint8_t)coop_wire(type, body, (size_t)size, s.out[at].data, sizeof s.out[at].data);
  // Out now if the rate allows (each transfer waits a round trip): the tokens as the last poll left them.
  flush_cable(s.tokenTime);
}

static void flush_cable(uint64_t now) {
  if (s.tokenTime)
    s.tokens += (double)(now - s.tokenTime) * SEND_RATE / 1000.0;
  s.tokenTime = now;
  if (s.tokens > SEND_BURST)
    s.tokens = SEND_BURST;
  while (s.outCount && s.tokens >= 1 && s.step == LO_LINKED) {
    if (!coop_channel_send(&s.ch, s.out[s.outHead].data, s.out[s.outHead].size)) {
      end(LOW_NETWORK);
      return;
    }
    s.sent++;
    s.tokens -= 1;
    s.outHead = (s.outHead + 1) % (int)(sizeof s.out / sizeof *s.out);
    s.outCount--;
  }
}

static void hello_of_me(struct coop_hello *h) {
  memset(h, 0, sizeof *h);
  h->protocol = COOP_LINK_PROTOCOL;
  snprintf(h->appVersion, sizeof h->appVersion, "%s", s.me.version);
  memcpy(h->romSha1, s.me.romSha1, 20);
  h->trainerId = s.me.trainerId;
  h->secretId = s.me.secretId;
  memcpy(h->name, s.me.name, 8);
  h->female = s.me.female;
}

static void send_hello(void) {
  struct coop_hello h;
  uint8_t buf[512];
  hello_of_me(&h);
  size_t n = coop_hello_encode(&h, buf, sizeof buf);
  if (n)
    send_frame(COOP_MSG_HELLO, buf, n);
}

static void send_bye(int reason) {
  uint8_t b = (uint8_t)reason;
  send_frame(COOP_MSG_BYE, &b, 1);
}

static bool start(const char *relay, const uint8_t secret[32], const struct link_online_me *me, uint64_t now) {
  link_online_leave();
  if (!buffers() || strlen(relay) >= sizeof s.relay)
    return false;
  memset(&s, 0, sizeof s);
  snprintf(s.relay, sizeof s.relay, "%s", relay);
  memcpy(s.secret, secret, 32);
  coop_x25519_public(s.pub, secret);
  s.me = *me;
  s.lobby = coop_ws_open(relay, "/v1/lobby");
  if (!s.lobby)
    return false;
  s.step = LO_CONNECTING;
  s.since = now;
  return true;
}

bool link_online_host(const char *relay, const uint8_t secret[32], const struct link_online_me *me, uint64_t now) {
  if (!start(relay, secret, me, now))
    return false;
  s.host = true;
  if (!coop_random(s.inviteSecret, sizeof s.inviteSecret)) {
    close_sockets();
    s.step = LO_IDLE;
    return false;
  }
  coop_invite_room(s.inviteSecret, s.roomId);
  cable = pk_link_net_driver(true, cable_send, NULL);
  return true;
}

bool link_online_join(const char *relay, const uint8_t secret[32], const struct link_online_me *me, const char *code,
                      uint64_t now) {
  char normal[7];
  if (!coop_code_normalize(code, normal) || !start(relay, secret, me, now))
    return false;
  memcpy(s.code, normal, 7);
  coop_code_show(s.code, s.shown);
  cable = pk_link_net_driver(false, cable_send, NULL);
  return true;
}

/* ---- the lobby ---- */

static void lobby_open(void) {
  uint8_t buf[600];
  size_t n = 0;
  if (s.host) {
    char invite[128], game[17];
    if (!coop_ticket_encode(s.pub, s.inviteSecret, invite, sizeof invite))
      return end(LOW_ERROR);
    coop_game_key(s.me.romSha1, game);
    n = coop_lobby_host(buf, sizeof buf, false, invite, game, "LINK PLAY");
    s.step = LO_HOSTING;
    // The room opens now too, so a joiner who finds the code finds us there.
    char path[64];
    snprintf(path, sizeof path, "/v1/rooms/%s", s.roomId);
    s.room = coop_ws_open(s.relay, path);
    if (!s.room)
      return end(LOW_NETWORK);
  } else {
    n = coop_lobby_find(buf, sizeof buf, s.code);
    s.step = LO_FINDING;
  }
  if (!n || !coop_ws_send(s.lobby, buf, n))
    end(LOW_NETWORK);
}

static void lobby_answer(const uint8_t *b, size_t size, uint64_t now) {
  struct coop_lobby_answer a;
  if (!coop_lobby_decode(b, size, &a))
    return end(LOW_ERROR);
  if (a.kind == COOP_LOBBY_ERROR) {
    if (a.reason == COOP_LOBBY_NOT_FOUND)
      return end(LOW_NOT_FOUND);
    return end(a.reason == COOP_LOBBY_LIMIT || a.reason == COOP_LOBBY_FULL ? LOW_LIMIT : LOW_ERROR);
  }
  if (s.host && s.step == LO_HOSTING && a.kind == COOP_LOBBY_HOSTED) {
    char normal[7];
    if (!coop_code_normalize(a.text, normal))
      return end(LOW_ERROR);
    memcpy(s.code, normal, 7);
    coop_code_show(s.code, s.shown);
    s.step = LO_WAITING;
    s.since = now;
  } else if (!s.host && s.step == LO_FINDING && a.kind == COOP_LOBBY_FOUND) {
    bool hasSecret = false;
    if (!coop_ticket_decode(a.text, s.hostKey, s.inviteSecret, &hasSecret) || !hasSecret)
      return end(LOW_ERROR);
    if (!memcmp(s.hostKey, s.pub, 32))
      return end(LOW_SAME_SAVE); // our own room (two windows on one data folder)
    coop_invite_room(s.inviteSecret, s.roomId);
    // The lobby's part is done: the rest goes through the room alone.
    coop_ws_close(s.lobby);
    s.lobby = NULL;
    char path[64];
    snprintf(path, sizeof path, "/v1/rooms/%s", s.roomId);
    s.room = coop_ws_open(s.relay, path);
    if (!s.room)
      return end(LOW_NETWORK);
    coop_channel_init(&s.ch, true, s.secret, s.hostKey, COOP_PATH_INVITE, s.roomId, now, room_pipe, NULL);
    s.haveChannel = true;
    s.step = LO_DIALING;
    s.since = now;
  }
  // Anything else (a ROOMS answer nobody asked for) is ignored, as the app does.
}

/* ---- the channel ---- */

static void channel_reset(void) {
  if (s.haveChannel)
    coop_channel_close(&s.ch, COOP_CLOSED);
  s.haveChannel = false;
  s.havePartner = false;
  s.pendingFrames = 0;
}

/* The host lets the joiner's channel go (DENY, a bad HELLO) and waits for the next one. */
static void host_refuse(int reason, uint64_t now) {
  send_bye(reason);
  channel_reset();
  s.step = LO_WAITING;
  s.since = now;
}

static void got_frame(const uint8_t *f, size_t size, uint64_t now) {
  const uint8_t *body;
  size_t bodySize;
  int type = coop_wire_type(f, size, &body, &bodySize);
  if (s.host && s.step != LO_LINKED) {
    // A pending joiner: its HELLO, a few small frames, nothing else counts.
    if (++s.pendingFrames > PENDING_FRAMES || size > PENDING_BYTES) {
      if (s.haveChannel)
        coop_channel_close(&s.ch, COOP_OVERFLOW);
      s.haveChannel = false;
      s.havePartner = false;
      s.pendingFrames = 0;
      s.step = LO_WAITING;
      s.since = now;
      return;
    }
  }
  if (type == COOP_MSG_BYE) {
    int reason = bodySize == 1 ? body[0] : COOP_ERROR;
    if (s.host && s.step != LO_LINKED) {
      channel_reset();
      s.step = LO_WAITING;
      s.since = now;
      return;
    }
    return end(s.step == LO_LINKED       ? LOW_LEFT
               : reason == COOP_DENIED    ? LOW_DENIED
               : reason == COOP_VERSION   ? LOW_VERSION
               : reason == COOP_NOT_ALLOWED ? LOW_SAME_SAVE
                                          : LOW_LEFT);
  }
  if (type == COOP_MSG_HELLO && !s.havePartner && (s.step == LO_HELLO || s.step == LO_WAIT_ACCEPT)) {
    struct coop_hello h, mine;
    if (!coop_hello_decode(body, bodySize, &h)) {
      if (s.host)
        return host_refuse(COOP_ERROR, now);
      send_bye(COOP_ERROR);
      return end(LOW_ERROR);
    }
    hello_of_me(&mine);
    int refuse = h.protocol != COOP_LINK_PROTOCOL  ? COOP_VERSION
                 : coop_hello_same_save(&h, &mine) ? COOP_NOT_ALLOWED
                                                   : 0;
    if (refuse) {
      if (s.host)
        return host_refuse(refuse, now);
      send_bye(refuse);
      return end(refuse == COOP_VERSION ? LOW_VERSION : LOW_SAME_SAVE);
    }
    s.partner = h;
    s.havePartner = true;
    if (s.host) {
      s.step = LO_ASK;
      s.since = now;
    }
    return;
  }
  if (type == COOP_MSG_LINK_ACCEPT && !s.host && s.step == LO_WAIT_ACCEPT && s.havePartner && !bodySize) {
    s.step = LO_LINKED;
    s.since = now;
    pk_link_net_peer(true);
    return;
  }
  if (s.step == LO_LINKED && (type == PK_CABLE_STATE || type == PK_CABLE_XFER || type == PK_CABLE_REPLY ||
                               type == PK_CABLE_CLOCK)) {
    s.received++;
    if (!pk_link_net_receive(type, body, (int)bodySize)) {
      send_bye(COOP_ERROR);
      end(LOW_ERROR);
    }
    return;
  }
  // Anything else is out of place: a pending joiner loses its place, a linked game its link.
  if (s.host && s.step != LO_LINKED)
    return host_refuse(COOP_ERROR, now);
  if (s.step == LO_LINKED || s.step == LO_WAIT_ACCEPT) {
    send_bye(COOP_ERROR);
    end(LOW_ERROR);
  }
}

static void channel_event(enum coop_channel_event e, uint64_t now) {
  if (e == COOP_CH_DECIDE) {
    // The host takes one joiner at a time; while it decides on one or plays, others are turned away.
    e = coop_channel_answer(&s.ch, s.step == LO_WAITING ? 0 : COOP_NOT_ALLOWED, now);
  }
  if (e == COOP_CH_OPENED) {
    s.since = now;
    s.pendingFrames = 0;
    if (s.host) {
      s.step = LO_HELLO; // its HELLO comes first; ours only with the yes
    } else {
      send_hello();
      s.step = LO_WAIT_ACCEPT;
    }
  } else if (e == COOP_CH_CLOSED) {
    int code = s.ch.code;
    bool before = s.ch.beforeOpen;
    s.haveChannel = false;
    if (s.host && s.step != LO_LINKED) {
      s.havePartner = false;
      s.step = LO_WAITING;
      s.since = now;
    } else {
      end(s.step == LO_LINKED       ? LOW_LEFT
          : code == COOP_VERSION     ? LOW_VERSION
          : code == COOP_NOT_ALLOWED ? LOW_LIMIT
          : code == COOP_TIMEOUT     ? LOW_TIMEOUT
          : before                   ? LOW_NETWORK
                                     : LOW_LEFT);
    }
  }
}

static void room_message(const uint8_t *b, size_t size, uint64_t now) {
  if (!size)
    return;
  if (b[0] == RELAY_PEER_JOINED && size == 1) {
    if (!s.host && s.haveChannel)
      coop_channel_begin(&s.ch); // the invite room's joiner starts the handshake
    return;
  }
  if (b[0] == RELAY_PEER_LEFT && size == 1) {
    if (s.host && s.step != LO_LINKED) {
      channel_reset();
      s.step = LO_WAITING;
      s.since = now;
    } else {
      end(s.step == LO_LINKED ? LOW_LEFT : LOW_NETWORK);
    }
    return;
  }
  if (b[0] != RELAY_DATA)
    return end(LOW_ERROR);
  if (s.host && !s.haveChannel) {
    if (s.step != LO_WAITING)
      return;
    coop_channel_init(&s.ch, false, s.secret, NULL, COOP_PATH_INVITE, s.roomId, now, room_pipe, NULL);
    s.haveChannel = true;
  }
  if (!s.haveChannel)
    return;
  size_t got = 0;
  enum coop_channel_event e = coop_channel_receive(&s.ch, b + 1, size - 1, now, frame, &got);
  if (e == COOP_CH_FRAME)
    got_frame(frame, got, now);
  else
    channel_event(e, now);
}

void link_online_poll(uint64_t now) {
  if (s.step == LO_IDLE || s.step == LO_ENDED)
    return;
  // The lobby.
  if (s.lobby) {
    int code = 0;
    int st = coop_ws_state(s.lobby, &code);
    if (st == COOP_WS_OPEN && !s.lobbyAsked) {
      s.lobbyAsked = true;
      lobby_open();
    }
    size_t n;
    while (s.lobby && s.step != LO_ENDED && (n = coop_ws_next(s.lobby, message, COOP_WS_MAX_MESSAGE)))
      lobby_answer(message, n, now);
    if (s.lobby && coop_ws_state(s.lobby, &code) == COOP_WS_CLOSED && s.step != LO_ENDED) {
      // The host's room code lives as long as its lobby socket.
      if (s.host || s.step == LO_CONNECTING || s.step == LO_FINDING)
        return end(LOW_NETWORK);
    }
  }
  // The room. The poll that joins the games stops there, so the cable's first messages wait for the caller to open
  // the game (it does so as soon as it sees LO_LINKED).
  if (s.room && s.step != LO_ENDED) {
    int code = 0;
    size_t n;
    enum link_online_step was = s.step;
    while (s.room && s.step != LO_ENDED && (n = coop_ws_next(s.room, message, COOP_WS_MAX_MESSAGE))) {
      room_message(message, n, now);
      if (was != LO_LINKED && s.step == LO_LINKED)
        break;
    }
    if (s.room && s.step != LO_ENDED && coop_ws_state(s.room, &code) == COOP_WS_CLOSED)
      return end(s.step == LO_LINKED ? LOW_LEFT : LOW_NETWORK);
  }
  if (s.step == LO_ENDED)
    return;
  if (s.haveChannel)
    channel_event(coop_channel_tick(&s.ch, now), now);
  if (s.step == LO_ENDED)
    return;
  // Steps that wait on the other side.
  if (s.step == LO_CONNECTING && now - s.since > 15000)
    return end(LOW_NETWORK);
  if (s.step == LO_DIALING && now - s.since > 20000)
    return end(LOW_TIMEOUT);
  if (s.step == LO_WAIT_ACCEPT && now - s.since > ACCEPT_MS)
    return end(LOW_TIMEOUT);
  // A joiner whose HELLO never comes loses its place (the app's pending peers expire the same way).
  if (s.host && s.step == LO_HELLO && now - s.since > PENDING_MS) {
    channel_reset();
    s.step = LO_WAITING;
    s.since = now;
  }
  if (s.step == LO_LINKED)
    flush_cable(now);
}

void link_online_answer(bool accept, uint64_t now) {
  if (!s.host || s.step != LO_ASK)
    return;
  if (!accept)
    return host_refuse(COOP_DENIED, now);
  send_hello();
  send_frame(COOP_MSG_LINK_ACCEPT, NULL, 0);
  // Nobody else can find the room now.
  if (s.lobby) {
    uint8_t b[1];
    if (coop_lobby_unhost(b, sizeof b))
      coop_ws_send(s.lobby, b, 1);
    coop_ws_close(s.lobby);
    s.lobby = NULL;
  }
  s.step = LO_LINKED;
  s.since = now;
  pk_link_net_peer(true);
}

void link_online_leave(void) {
  if (s.step == LO_LINKED && s.haveChannel)
    send_bye(COOP_CLOSED);
  if (s.haveChannel)
    coop_channel_close(&s.ch, COOP_CLOSED);
  s.haveChannel = false;
  close_sockets();
  if (s.step != LO_IDLE)
    pk_link_net_peer(false);
  coop_wipe(s.secret, sizeof s.secret);
  s.step = LO_IDLE;
}

enum link_online_step link_online_step(void) { return s.step; }
enum link_online_why link_online_why(void) { return s.why; }
bool link_online_is_host(void) { return s.host; }
const char *link_online_code(void) { return s.shown; }
const struct coop_hello *link_online_partner(void) { return s.havePartner ? &s.partner : NULL; }
struct GBASIODriver *link_online_cable(void) { return cable; }
uint32_t link_online_sent(void) { return s.sent; }
uint32_t link_online_received(void) { return s.received; }

bool link_online_secret(const char *root, uint8_t out[32]) {
  char dir[1100], path[1200], tmp[1210];
  snprintf(dir, sizeof dir, "%s/coop", root);
  snprintf(path, sizeof path, "%s/secret.key", dir);
  FILE *f = fopen(path, "rb");
  if (f) {
    size_t got = fread(out, 1, 32, f);
    int extra = fgetc(f);
    fclose(f);
    if (got == 32 && extra == EOF)
      return true;
    // A file of another size is replaced, as the app's CoopIdentity does; a read error on a right-sized one is not.
    if (got == 32)
      return false;
  }
  if (!pocket_mkdir(dir) || !coop_random(out, 32))
    return false;
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  f = fopen(tmp, "wb");
  if (!f)
    return false;
  bool ok = fwrite(out, 1, 32, f) == 32;
  ok = fflush(f) == 0 && ok;
  ok = fclose(f) == 0 && ok;
  return ok && pocket_replace(tmp, path);
}
