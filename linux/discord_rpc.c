/* DISCORD STATUS: see discord_rpc.h. The protocol is Discord's documented RPC over IPC: a handshake (opcode 0, the
 * application ID), then SET_ACTIVITY commands (opcode 1) carrying JSON. */
#include "discord_rpc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>
#endif

#ifndef POCKET_DISCORD_APP_ID
#define POCKET_DISCORD_APP_ID ""
#endif

const char *const pocket_discord_names[POCKET_DISCORD_SETTINGS] = {"OFF", "GAME", "DETAILS"};

/* A JSON string's inside: quotes, backslashes and control characters escaped; UTF-8 passes as it is. */
static size_t esc(char *out, size_t n, const char *s) {
  size_t len = 0;
  for (; s && *s; s++) {
    unsigned char ch = (unsigned char)*s;
    char buf[8];
    const char *put = buf;
    if (ch == '"' || ch == '\\')
      buf[0] = '\\', buf[1] = (char)ch, buf[2] = 0;
    else if (ch < 0x20)
      snprintf(buf, sizeof buf, "\\u%04x", ch);
    else
      buf[0] = (char)ch, buf[1] = 0;
    for (; *put; put++, len++)
      if (out && len + 1 < n)
        out[len] = *put;
  }
  if (out && n)
    out[len < n ? len : n - 1] = 0;
  return len;
}

struct buf {
  char *p;
  size_t n, len;
};
static void add(struct buf *b, const char *s) {
  size_t k = strlen(s);
  if (b->p && b->len + k < b->n)
    memcpy(b->p + b->len, s, k + 1);
  else if (b->p && b->n)
    b->p[b->len < b->n ? b->len : b->n - 1] = 0, b->p[b->n - 1] = 0;
  b->len += k;
}
static void add_str(struct buf *b, const char *key, const char *value, bool *first) {
  if (!value || !*value)
    return;
  char tmp[600];
  if (!*first)
    add(b, ",");
  *first = false;
  add(b, "\"");
  add(b, key);
  add(b, "\":\"");
  esc(tmp, sizeof tmp, value);
  add(b, tmp);
  add(b, "\"");
}

size_t discord_activity_json(char *out, size_t n, long pid, const struct discord_activity *a, unsigned nonce) {
  struct buf b = {out, n, 0};
  if (out && n)
    out[0] = 0;
  char num[64];
  snprintf(num, sizeof num, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%ld,\"activity\":", pid);
  add(&b, num);
  if (!a) {
    add(&b, "null");
  } else {
    bool first = true;
    add(&b, "{");
    add_str(&b, "details", a->details, &first);
    add_str(&b, "state", a->state, &first);
    if (a->start > 0) {
      snprintf(num, sizeof num, "%s\"timestamps\":{\"start\":%lld}", first ? "" : ",", a->start);
      add(&b, num);
      first = false;
    }
    if (a->largeImage[0]) {
      bool inner = true;
      add(&b, first ? "\"assets\":{" : ",\"assets\":{");
      first = false;
      add_str(&b, "large_image", a->largeImage, &inner);
      add_str(&b, "large_text", a->largeText, &inner);
      add(&b, "}");
    }
    add(&b, "}");
  }
  snprintf(num, sizeof num, "},\"nonce\":\"%u\"}", nonce);
  add(&b, num);
  return b.len;
}

size_t discord_handshake_json(char *out, size_t n, const char *appId) {
  char id[64];
  esc(id, sizeof id, appId ? appId : "");
  int len = snprintf(out, n, "{\"v\":1,\"client_id\":\"%s\"}", id);
  return len < 0 ? 0 : (size_t)len;
}

size_t discord_frame(unsigned char *out, size_t n, int opcode, const char *json) {
  size_t len = strlen(json);
  if (len + 8 > n || len > 0xFFFFFF)
    return 0;
  uint32_t op = (uint32_t)opcode, l = (uint32_t)len;
  for (int i = 0; i < 4; i++) {
    out[i] = (unsigned char)(op >> (8 * i));
    out[4 + i] = (unsigned char)(l >> (8 * i));
  }
  memcpy(out + 8, json, len);
  return len + 8;
}

const char *discord_app_id(void) {
  const char *env = getenv("POCKET_DISCORD_APP_ID");
  return env && *env ? env : POCKET_DISCORD_APP_ID;
}

int discord_socket_dirs(const char *dirs[], int max) {
  int n = 0;
#ifdef _WIN32
  (void)dirs;
  (void)max;
#else
  static char flatpak[600], snap[600];
  const char *base = getenv("XDG_RUNTIME_DIR");
  if (!base || !*base)
    base = getenv("TMPDIR");
  if (!base || !*base)
    base = getenv("TMP");
  if (!base || !*base)
    base = getenv("TEMP");
  if (!base || !*base)
    base = "/tmp";
  snprintf(flatpak, sizeof flatpak, "%s/app/com.discordapp.Discord", base);
  snprintf(snap, sizeof snap, "%s/snap.discord", base);
  if (n < max)
    dirs[n++] = base;
  if (n < max)
    dirs[n++] = flatpak;
  if (n < max)
    dirs[n++] = snap;
#endif
  return n;
}

/* ---- The connection ---- */

#ifdef _WIN32
static HANDLE pipeH = INVALID_HANDLE_VALUE;
static bool conn_open(void) {
  for (int i = 0; i < 10; i++) {
    char name[64];
    snprintf(name, sizeof name, "\\\\.\\pipe\\discord-ipc-%d", i);
    pipeH = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (pipeH != INVALID_HANDLE_VALUE)
      return true;
  }
  return false;
}
static void conn_close(void) {
  if (pipeH != INVALID_HANDLE_VALUE)
    CloseHandle(pipeH);
  pipeH = INVALID_HANDLE_VALUE;
}
static bool conn_write(const unsigned char *p, size_t n) {
  DWORD done = 0;
  return pipeH != INVALID_HANDLE_VALUE && WriteFile(pipeH, p, (DWORD)n, &done, NULL) && done == n;
}
/* Reads what's waiting, waiting up to waitMs for something. -1 = the pipe broke. */
static int conn_drain(unsigned waitMs) {
  unsigned char buf[4096];
  int got = 0;
  for (unsigned t = 0;; t += 10) {
    DWORD avail = 0;
    if (!PeekNamedPipe(pipeH, NULL, 0, NULL, &avail, NULL))
      return -1;
    if (avail) {
      DWORD r = 0;
      if (!ReadFile(pipeH, buf, avail < sizeof buf ? avail : sizeof buf, &r, NULL))
        return -1;
      got += (int)r;
      continue;
    }
    if (got || t >= waitMs)
      return got;
    Sleep(10);
  }
}
#else
static int sock = -1;
static bool conn_open(void) {
  const char *dirs[4];
  int nd = discord_socket_dirs(dirs, 4);
  for (int d = 0; d < nd; d++)
    for (int i = 0; i < 10; i++) {
      struct sockaddr_un addr;
      memset(&addr, 0, sizeof addr);
      addr.sun_family = AF_UNIX;
      if (snprintf(addr.sun_path, sizeof addr.sun_path, "%s/discord-ipc-%d", dirs[d], i) >= (int)sizeof addr.sun_path)
        continue;
      int s = socket(AF_UNIX, SOCK_STREAM, 0);
      if (s < 0)
        return false;
#ifdef SO_NOSIGPIPE
      int one = 1;
      setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
      if (connect(s, (struct sockaddr *)&addr, sizeof addr) == 0) {
        sock = s;
        return true;
      }
      close(s);
    }
  return false;
}
static void conn_close(void) {
  if (sock >= 0)
    close(sock);
  sock = -1;
}
static bool conn_write(const unsigned char *p, size_t n) {
  while (sock >= 0 && n) {
#ifdef MSG_NOSIGNAL
    ssize_t w = send(sock, p, n, MSG_NOSIGNAL);
#else
    ssize_t w = send(sock, p, n, 0);
#endif
    if (w <= 0)
      return false;
    p += w;
    n -= (size_t)w;
  }
  return sock >= 0;
}
static int conn_drain(unsigned waitMs) {
  unsigned char buf[4096];
  int got = 0;
  /* A zero timeout would mean "wait forever": with no wait, never block. */
  struct timeval tv = {(time_t)(waitMs / 1000), (suseconds_t)(waitMs % 1000) * 1000};
  if (waitMs)
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  for (;;) {
    ssize_t r = recv(sock, buf, sizeof buf, got || !waitMs ? MSG_DONTWAIT : 0);
    if (r > 0) {
      got += (int)r;
      continue;
    }
    if (r == 0)
      return -1; /* Discord closed it */
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
      return got;
    return -1;
  }
}
#endif

static bool connected, wanted, sentOnce;
static unsigned lastTry, lastSend;
static bool haveTry, pending;
static struct discord_activity want, sent;
static unsigned nonce;

static long self_pid(void) {
#ifdef _WIN32
  return (long)GetCurrentProcessId();
#else
  return (long)getpid();
#endif
}

static bool send_json(int op, const char *json) {
  unsigned char frame[2048];
  size_t n = discord_frame(frame, sizeof frame, op, json);
  return n && conn_write(frame, n);
}

static bool connect_now(void) {
  const char *id = discord_app_id();
  if (!*id || !conn_open())
    return false;
  char json[128];
  discord_handshake_json(json, sizeof json, id);
  /* READY (or an error, and the connection closed) comes back first. */
  if (!send_json(0, json) || conn_drain(500) <= 0) {
    conn_close();
    return false;
  }
  return true;
}

static void push(unsigned nowMs) {
  char json[1600];
  discord_activity_json(json, sizeof json, self_pid(), wanted ? &want : NULL, ++nonce);
  if (!send_json(1, json) || conn_drain(0) < 0) {
    conn_close();
    connected = false;
    return;
  }
  sent = want;
  sentOnce = true;
  lastSend = nowMs;
  pending = false;
}

void discord_presence(const struct discord_activity *a, unsigned nowMs) {
  bool w = a != NULL;
  if (w != wanted || (a && memcmp(a, &want, sizeof want))) {
    wanted = w;
    if (a)
      want = *a;
    else
      memset(&want, 0, sizeof want);
    pending = true;
  }
  if (!pending)
    return;
  if (!connected) {
    if (!wanted && !sentOnce)
      return; /* nothing to clear */
    if (haveTry && nowMs - lastTry < 20000)
      return;
    haveTry = true;
    lastTry = nowMs;
    connected = connect_now();
    if (!connected)
      return;
    sentOnce = false;
  }
  /* Discord's limit: an update every 15 seconds; the latest waits its turn. The first and a clear go at once. */
  if (sentOnce && wanted && nowMs - lastSend < 15000)
    return;
  push(nowMs);
}

void discord_close(void) {
  if (connected) {
    wanted = false;
    char json[256];
    discord_activity_json(json, sizeof json, self_pid(), NULL, ++nonce);
    send_json(1, json);
    conn_drain(100);
  }
  conn_close();
  connected = sentOnce = pending = wanted = false;
  haveTry = false;
  memset(&want, 0, sizeof want);
}

bool discord_connected(void) { return connected; }
