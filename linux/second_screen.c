/* SECOND SCREEN's server (second_screen.h). GPL-3.0, see ../NOTICE. */
#ifdef _WIN32
#define _CRT_RAND_S
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET ss_socket;
#define SS_NONE INVALID_SOCKET
#define ss_close closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int ss_socket;
#define SS_NONE (-1)
#define ss_close close
#endif

#include "second_screen.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "second_screen_page.h" // SECOND_SCREEN_PAGE: second_screen.html's bytes (CMakeLists.txt)

#define REQUEST_MAX 2048
#define READ_MS 2000     // a phone that sends nothing in this long is dropped
#define VIEWER_MS 5000   // a phone counts as watching this long after it last asked
#define VIEWERS 8

static SDL_Thread *thread;
static SDL_mutex *lock;
static SDL_atomic_t stopping;
static ss_socket listener = SS_NONE;
static char token[SECOND_SCREEN_TOKEN + 1];
static char *state;      // the JSON last published (under lock)
static size_t stateLen;
static struct {
  uint32_t address, at;
} viewers[VIEWERS];       // under lock

bool second_screen_private_ipv4(uint32_t a) {
  return (a >> 24) == 10 || (a >> 20) == (172u << 4 | 1) || (a >> 16) == (192u << 8 | 168) ||
         (a >> 16) == (169u << 8 | 254) || (a >> 24) == 127;
}

bool second_screen_token_ok(const char *given, size_t givenLen, const char *tok) {
  size_t n = strlen(tok);
  unsigned diff = givenLen != n || n == 0;
  for (size_t i = 0; i < n; i++)
    diff |= (unsigned)(unsigned char)tok[i] ^ (unsigned)(unsigned char)(i < givenLen ? given[i] : 0);
  return diff == 0;
}

enum second_screen_route second_screen_route_of(const char *request, const char *tok) {
  if (!request || !tok || !*tok)
    return SS_BAD_REQUEST;
  const char *sp = strchr(request, ' ');
  if (!sp || sp == request)
    return SS_BAD_REQUEST;
  const char *path = sp + 1, *end = strchr(path, ' ');
  if (!end || end == path || strncmp(end + 1, "HTTP/1.", 7))
    return SS_BAD_REQUEST;
  if (sp - request != 3 || strncmp(request, "GET", 3))
    return SS_BAD_METHOD;
  if (*path != '/')
    return SS_NOT_FOUND;
  path++;
  const char *q = path;
  while (q < end && *q != '?')
    q++; // a query (a cache-buster) is ignored
  const char *slash = memchr(path, '/', (size_t)(q - path));
  size_t tokLen = slash ? (size_t)(slash - path) : (size_t)(q - path);
  if (!second_screen_token_ok(path, tokLen, tok))
    return SS_NOT_FOUND;
  if (!slash || slash + 1 == q)
    return SS_PAGE; // /TOKEN and /TOKEN/
  size_t rest = (size_t)(q - slash - 1);
  if (rest == 5 && !strncmp(slash + 1, "state", 5))
    return SS_STATE;
  return SS_NOT_FOUND;
}

bool second_screen_new_token(char *out, size_t size) {
  static const char LETTERS[] = "abcdefghijkmnpqrstuvwxyz23456789"; // 32, no l, o, 0 or 1 (typed by hand)
  if (size < SECOND_SCREEN_TOKEN + 1)
    return false;
  unsigned char bytes[SECOND_SCREEN_TOKEN];
#ifdef _WIN32
  for (int i = 0; i < SECOND_SCREEN_TOKEN; i++) {
    unsigned int r;
    if (rand_s(&r))
      return false;
    bytes[i] = (unsigned char)r;
  }
#else
  FILE *f = fopen("/dev/urandom", "rb");
  if (!f)
    return false;
  size_t got = fread(bytes, 1, sizeof bytes, f);
  fclose(f);
  if (got != sizeof bytes)
    return false;
#endif
  for (int i = 0; i < SECOND_SCREEN_TOKEN; i++)
    out[i] = LETTERS[bytes[i] & 31];
  out[SECOND_SCREEN_TOKEN] = 0;
  return true;
}

void second_screen_json_escape(const char *s, char *out, size_t size) {
  size_t n = 0;
  if (!size)
    return;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    char esc[8];
    if (c == '"' || c == '\\')
      snprintf(esc, sizeof esc, "\\%c", c);
    else if (c < 0x20)
      snprintf(esc, sizeof esc, "\\u%04x", c);
    else
      esc[0] = (char)c, esc[1] = 0;
    size_t k = strlen(esc);
    if (n + k + 1 > size)
      break;
    memcpy(out + n, esc, k);
    n += k;
  }
  // A cut through a UTF-8 letter leaves no half of it.
  while (n > 0 && ((unsigned char)out[n - 1] & 0xC0) == 0x80) {
    size_t lead = n - 1;
    while (lead > 0 && ((unsigned char)out[lead] & 0xC0) == 0x80)
      lead--;
    unsigned char l = (unsigned char)out[lead];
    size_t want = l >= 0xF0 ? 4 : l >= 0xE0 ? 3 : l >= 0xC0 ? 2 : 1;
    if (n - lead >= want)
      break;
    n = lead;
  }
  if (n > 0 && ((unsigned char)out[n - 1] & 0xC0) == 0xC0)
    n--;
  out[n] = 0;
}

void second_screen_publish(const char *json) {
  if (!lock || !json)
    return;
  size_t n = strlen(json);
  if (n > SECOND_SCREEN_JSON_MAX)
    return;
  char *copy = malloc(n + 1);
  if (!copy)
    return;
  memcpy(copy, json, n + 1);
  SDL_LockMutex(lock);
  free(state);
  state = copy;
  stateLen = n;
  SDL_UnlockMutex(lock);
}

int second_screen_viewers(void) {
  if (!lock)
    return 0;
  int n = 0;
  uint32_t now = SDL_GetTicks();
  SDL_LockMutex(lock);
  for (int i = 0; i < VIEWERS; i++)
    n += viewers[i].at && (int32_t)(now - viewers[i].at) < VIEWER_MS; // `at` may be a tick ahead of `now`
  SDL_UnlockMutex(lock);
  return n;
}

static void seen(uint32_t address) {
  uint32_t now = SDL_GetTicks() | 1;
  SDL_LockMutex(lock);
  int slot = 0;
  for (int i = 0; i < VIEWERS; i++) {
    if (viewers[i].address == address) {
      slot = i;
      break;
    }
    if (viewers[i].at < viewers[slot].at)
      slot = i;
  }
  viewers[slot].address = address;
  viewers[slot].at = now;
  SDL_UnlockMutex(lock);
}

static void send_all(ss_socket s, const char *p, size_t n) {
  while (n > 0) {
    int sent = (int)send(s, p, n > 65536 ? 65536 : (int)n, 0);
    if (sent <= 0)
      return;
    p += sent;
    n -= (size_t)sent;
  }
}

static void answer(ss_socket s, int code, const char *type, const char *body, size_t len) {
  const char *reason = code == 200 ? "OK" : code == 404 ? "Not Found" : code == 405 ? "Method Not Allowed" : "Bad Request";
  char head[640];
  int n = snprintf(head, sizeof head,
                   "HTTP/1.1 %d %s\r\n"
                   "Content-Type: %s\r\n"
                   "Content-Length: %zu\r\n"
                   "Cache-Control: no-store\r\n"
                   "X-Content-Type-Options: nosniff\r\n"
                   "Referrer-Policy: no-referrer\r\n"
                   "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
                   "connect-src 'self'; img-src 'self' data:; base-uri 'none'; form-action 'none'; frame-ancestors "
                   "'none'\r\n"
                   "Connection: close\r\n\r\n",
                   code, reason, type, len);
  send_all(s, head, (size_t)n);
  send_all(s, body, len);
}

static void serve(ss_socket s, uint32_t from) {
  char req[REQUEST_MAX + 1];
  size_t got = 0;
  req[0] = 0;
  uint32_t until = SDL_GetTicks() + READ_MS;
  // The request line and headers (only the first line matters): up to the blank line, or the buffer's end.
  while (got < REQUEST_MAX && !strstr(req, "\r\n\r\n")) {
    int left = (int)(until - SDL_GetTicks());
    if (left <= 0 || SDL_AtomicGet(&stopping))
      return;
    fd_set r;
    FD_ZERO(&r);
    FD_SET(s, &r);
    struct timeval tv = {0, (left > 200 ? 200 : left) * 1000};
    int ready = select((int)s + 1, &r, NULL, NULL, &tv);
    if (ready < 0)
      return;
    if (ready == 0)
      continue;
    int n = (int)recv(s, req + got, (int)(REQUEST_MAX - got), 0);
    if (n <= 0)
      break;
    got += (size_t)n;
    req[got] = 0;
  }
  req[got] = 0;
  char *eol = strstr(req, "\r\n");
  if (!eol) {
    answer(s, 400, "text/plain", "bad request\n", 12);
    return;
  }
  *eol = 0;
  switch (second_screen_route_of(req, token)) {
  case SS_PAGE:
    answer(s, 200, "text/html; charset=utf-8", (const char *)SECOND_SCREEN_PAGE, sizeof SECOND_SCREEN_PAGE);
    break;
  case SS_STATE: {
    seen(from); // only a page that holds the token and polls counts as watching
    SDL_LockMutex(lock);
    size_t n = state ? stateLen : 2;
    char *copy = malloc(n + 1);
    if (copy)
      memcpy(copy, state ? state : "{}", n + 1);
    SDL_UnlockMutex(lock);
    if (copy)
      answer(s, 200, "application/json; charset=utf-8", copy, n);
    free(copy);
    break;
  }
  case SS_BAD_METHOD: answer(s, 405, "text/plain", "read only\n", 10); break;
  case SS_BAD_REQUEST: answer(s, 400, "text/plain", "bad request\n", 12); break;
  default: answer(s, 404, "text/plain", "not found\n", 10); break;
  }
}

static int loop(void *unused) {
  (void)unused;
  while (!SDL_AtomicGet(&stopping)) {
    fd_set r;
    FD_ZERO(&r);
    FD_SET(listener, &r);
    struct timeval tv = {0, 200 * 1000};
    int ready = select((int)listener + 1, &r, NULL, NULL, &tv);
    if (ready <= 0)
      continue;
    struct sockaddr_in peer;
#ifdef _WIN32
    int peerLen = sizeof peer;
#else
    socklen_t peerLen = sizeof peer;
#endif
    ss_socket s = accept(listener, (struct sockaddr *)&peer, &peerLen);
    if (s == SS_NONE)
      continue;
    // Bound to the home network's address already; a peer from anywhere else is turned away all the same.
    uint32_t from = ntohl(peer.sin_addr.s_addr);
    if (peer.sin_family == AF_INET && second_screen_private_ipv4(from)) {
      serve(s, from);
    }
    ss_close(s);
  }
  return 0;
}

/* This computer's address on the home network: the one its route out would use (a UDP socket's connect sends
 * nothing). 0 when it has none, or only a public one. */
static uint32_t home_address(void) {
  ss_socket u = socket(AF_INET, SOCK_DGRAM, 0);
  if (u == SS_NONE)
    return 0;
  struct sockaddr_in to = {0};
  to.sin_family = AF_INET;
  to.sin_port = htons(9);
  to.sin_addr.s_addr = htonl(0x0AFEFEFE); // 10.254.254.254: any address takes the default route
  uint32_t a = 0;
  if (!connect(u, (struct sockaddr *)&to, sizeof to)) {
    struct sockaddr_in me;
#ifdef _WIN32
    int len = sizeof me;
#else
    socklen_t len = sizeof me;
#endif
    if (!getsockname(u, (struct sockaddr *)&me, &len))
      a = ntohl(me.sin_addr.s_addr);
  }
  ss_close(u);
  return a && second_screen_private_ipv4(a) && (a >> 24) != 127 ? a : 0;
}

bool second_screen_running(void) { return thread != NULL; }

bool second_screen_start(char *url, size_t urlSize, const char **why) {
  static char last[SECOND_SCREEN_URL];
  const char *dummy;
  if (!why)
    why = &dummy;
  *why = "";
  if (thread) {
    snprintf(url, urlSize, "%s", last);
    return true;
  }
#ifdef _WIN32
  static bool wsa;
  if (!wsa) {
    WSADATA d;
    if (WSAStartup(MAKEWORD(2, 2), &d)) {
      *why = "NO NETWORK";
      return false;
    }
    wsa = true;
  }
#endif
  const char *here = getenv("POCKET_SECOND_SCREEN_LOOPBACK");
  uint32_t address = here && *here == '1' ? 0x7F000001u : home_address();
  if (!address) {
    *why = "NO HOME NETWORK";
    return false;
  }
  if (!second_screen_new_token(token, sizeof token)) {
    *why = "COULDN'T START";
    return false;
  }
  listener = socket(AF_INET, SOCK_STREAM, 0);
  if (listener == SS_NONE) {
    *why = "COULDN'T START";
    return false;
  }
  struct sockaddr_in at = {0};
  at.sin_family = AF_INET;
  at.sin_addr.s_addr = htonl(address);
  at.sin_port = 0; // a free port
#ifdef _WIN32
  // Nothing else may take the same port while it's ours.
  BOOL exclusive = TRUE;
  setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&exclusive, sizeof exclusive);
#endif
  struct sockaddr_in bound;
#ifdef _WIN32
  int boundLen = sizeof bound;
#else
  socklen_t boundLen = sizeof bound;
#endif
  if (bind(listener, (struct sockaddr *)&at, sizeof at) || listen(listener, 8) ||
      getsockname(listener, (struct sockaddr *)&bound, &boundLen)) {
    ss_close(listener);
    listener = SS_NONE;
    *why = "COULDN'T START";
    return false;
  }
  if (!lock)
    lock = SDL_CreateMutex();
  SDL_AtomicSet(&stopping, 0);
  memset(viewers, 0, sizeof viewers);
  thread = lock ? SDL_CreateThread(loop, "second screen", NULL) : NULL;
  if (!thread) {
    ss_close(listener);
    listener = SS_NONE;
    *why = "COULDN'T START";
    return false;
  }
  snprintf(last, sizeof last, "http://%u.%u.%u.%u:%u/%s/", address >> 24, address >> 16 & 255, address >> 8 & 255,
           address & 255, (unsigned)ntohs(bound.sin_port), token);
  snprintf(url, urlSize, "%s", last);
  return true;
}

void second_screen_stop(void) {
  if (!thread)
    return;
  SDL_AtomicSet(&stopping, 1);
  SDL_WaitThread(thread, NULL);
  thread = NULL;
  ss_close(listener);
  listener = SS_NONE;
  memset(token, 0, sizeof token);
  SDL_LockMutex(lock);
  free(state);
  state = NULL;
  stateLen = 0;
  SDL_UnlockMutex(lock);
}
