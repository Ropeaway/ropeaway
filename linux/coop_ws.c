/* GPL-3.0, see ../NOTICE. The co-op relay's WebSocket client (coop_ws.h). */
#include "coop_ws.h"
#include "coop_crypto.h"
#include "product.h"
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <strings.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <unistd.h>
#endif

#define MAX_QUEUED 1024

struct msg {
  struct msg *next;
  size_t size;
  uint8_t data[];
};

struct coop_ws {
  pthread_t thread;
  bool started;
  pthread_mutex_t lock;
  int state, code;
  bool closing;
  struct msg *inHead, *inTail;
  int inCount;
  char host[256], path[512];
  int port;
  bool secure;
#ifdef _WIN32
  HINTERNET session, connect, request, socket;
  pthread_mutex_t sendLock;
#else
  int fd, wake[2];
  struct msg *outHead, *outTail;
  int outCount;
  void *ssl;
#endif
};

/* ---- news ---- */

static pthread_mutex_t newsLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t newsCond = PTHREAD_COND_INITIALIZER;
static unsigned newsCount;

static void news(void) {
  pthread_mutex_lock(&newsLock);
  newsCount++;
  pthread_cond_broadcast(&newsCond);
  pthread_mutex_unlock(&newsLock);
}

unsigned coop_ws_news(void) {
  pthread_mutex_lock(&newsLock);
  unsigned n = newsCount;
  pthread_mutex_unlock(&newsLock);
  return n;
}

void coop_ws_wait(unsigned seen, int ms) {
  if (ms <= 0)
    return;
  struct timespec until;
  clock_gettime(CLOCK_REALTIME, &until);
  until.tv_sec += ms / 1000;
  until.tv_nsec += (long)(ms % 1000) * 1000000L;
  if (until.tv_nsec >= 1000000000L)
    until.tv_sec++, until.tv_nsec -= 1000000000L;
  pthread_mutex_lock(&newsLock);
  while (newsCount == seen)
    if (pthread_cond_timedwait(&newsCond, &newsLock, &until) == ETIMEDOUT)
      break;
  pthread_mutex_unlock(&newsLock);
}

/* ---- the common part ---- */

static void set_state(struct coop_ws *ws, int state, int code) {
  pthread_mutex_lock(&ws->lock);
  if (ws->state != COOP_WS_CLOSED) {
    ws->state = state;
    if (state == COOP_WS_CLOSED)
      ws->code = code;
  }
  pthread_mutex_unlock(&ws->lock);
  news();
}

/* A whole message in; false (and the socket should close, 4429-like) when too many are waiting. */
static bool push_in(struct coop_ws *ws, const uint8_t *data, size_t size) {
  struct msg *m = malloc(sizeof *m + size);
  if (!m)
    return false;
  m->next = NULL;
  m->size = size;
  memcpy(m->data, data, size);
  pthread_mutex_lock(&ws->lock);
  bool ok = ws->inCount < MAX_QUEUED;
  if (ok) {
    if (ws->inTail)
      ws->inTail->next = m;
    else
      ws->inHead = m;
    ws->inTail = m;
    ws->inCount++;
  }
  pthread_mutex_unlock(&ws->lock);
  if (!ok)
    free(m);
  news();
  return ok;
}

int coop_ws_state(struct coop_ws *ws, int *code) {
  pthread_mutex_lock(&ws->lock);
  int s = ws->state;
  // A closed socket still hands out what came before it closed.
  if (s == COOP_WS_CLOSED && ws->inHead)
    s = COOP_WS_OPEN;
  if (code)
    *code = ws->code;
  pthread_mutex_unlock(&ws->lock);
  return s;
}

size_t coop_ws_next(struct coop_ws *ws, uint8_t *out, size_t cap) {
  pthread_mutex_lock(&ws->lock);
  struct msg *m = ws->inHead;
  if (m) {
    ws->inHead = m->next;
    if (!ws->inHead)
      ws->inTail = NULL;
    ws->inCount--;
  }
  pthread_mutex_unlock(&ws->lock);
  if (!m)
    return 0;
  size_t n = m->size;
  if (n > cap || n == 0) {
    free(m);
    set_state(ws, COOP_WS_CLOSED, 1009);
    return 0;
  }
  memcpy(out, m->data, n);
  free(m);
  return n;
}

static bool parse_base(struct coop_ws *ws, const char *base, const char *path) {
  const char *rest;
  if (!strncmp(base, "https://", 8))
    ws->secure = true, rest = base + 8, ws->port = 443;
  else if (!strncmp(base, "http://", 7))
    ws->secure = false, rest = base + 7, ws->port = 80;
  else
    return false;
  size_t hostLen = strcspn(rest, ":/");
  if (!hostLen || hostLen >= sizeof ws->host)
    return false;
  memcpy(ws->host, rest, hostLen);
  ws->host[hostLen] = 0;
  for (const char *c = ws->host; *c; c++)
    if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '.' || *c == '-'))
      return false;
  rest += hostLen;
  if (*rest == ':') {
    char *end;
    long port = strtol(rest + 1, &end, 10);
    if (port < 1 || port > 65535 || end == rest + 1)
      return false;
    ws->port = (int)port;
    rest = end;
  }
  if (*rest && strcmp(rest, "/"))
    return false;
  if (path[0] != '/' || strlen(path) >= sizeof ws->path)
    return false;
  snprintf(ws->path, sizeof ws->path, "%s", path);
  return true;
}

static void free_queue(struct msg *m) {
  while (m) {
    struct msg *next = m->next;
    free(m);
    m = next;
  }
}

#ifdef _WIN32
/* ---- Windows: WinHTTP's WebSocket ---- */

static void *ws_thread(void *arg) {
  struct coop_ws *ws = arg;
  wchar_t whost[256], wpath[512];
  MultiByteToWideChar(CP_UTF8, 0, ws->host, -1, whost, 256);
  MultiByteToWideChar(CP_UTF8, 0, ws->path, -1, wpath, 512);
  HINTERNET s = WinHttpOpen(PRODUCT_NAME_W, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                            WINHTTP_NO_PROXY_BYPASS, 0);
  HINTERNET c = s ? WinHttpConnect(s, whost, (INTERNET_PORT)ws->port, 0) : NULL;
  HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", wpath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       ws->secure ? WINHTTP_FLAG_SECURE : 0)
                  : NULL;
  pthread_mutex_lock(&ws->lock);
  ws->session = s, ws->connect = c, ws->request = r;
  bool closing = ws->closing;
  pthread_mutex_unlock(&ws->lock);
  if (!r || closing) {
    set_state(ws, COOP_WS_CLOSED, 1006);
    return NULL;
  }
  // The lobby socket can sit quiet for minutes: no receive time-out (the relay's pings and our own keep it honest).
  WinHttpSetTimeouts(r, 10000, 10000, 10000, 0);
  DWORD status = 0, statusSize = sizeof status;
  bool ok = WinHttpSetOption(r, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, NULL, 0) &&
            WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) && WinHttpReceiveResponse(r, NULL) &&
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, NULL, &status, &statusSize,
                                NULL) &&
            status == 101;
  HINTERNET w = ok ? WinHttpWebSocketCompleteUpgrade(r, 0) : NULL;
  pthread_mutex_lock(&ws->lock);
  if (ws->request) {
    WinHttpCloseHandle(ws->request);
    ws->request = NULL;
  }
  if (w && ws->closing) {
    WinHttpCloseHandle(w);
    w = NULL;
  }
  ws->socket = w;
  pthread_mutex_unlock(&ws->lock);
  if (!w) {
    set_state(ws, COOP_WS_CLOSED, 1006);
    return NULL;
  }
  set_state(ws, COOP_WS_OPEN, 0);
  uint8_t *buf = malloc(COOP_WS_MAX_MESSAGE);
  size_t len = 0;
  int code = buf ? 1006 : 1011;
  while (buf) {
    DWORD got = 0;
    WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
    if (len >= COOP_WS_MAX_MESSAGE) {
      code = 1009;
      break;
    }
    DWORD err = WinHttpWebSocketReceive(w, buf + len, (DWORD)(COOP_WS_MAX_MESSAGE - len), &got, &type);
    if (err != NO_ERROR)
      break;
    if (type == WINHTTP_WEB_SOCKET_BINARY_FRAGMENT_BUFFER_TYPE) {
      len += got;
    } else if (type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE) {
      len += got;
      if (len && !push_in(ws, buf, len)) {
        code = 1008;
        break;
      }
      len = 0;
    } else if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {
      USHORT st = 1005;
      DWORD reasonSize = 0;
      BYTE reason[123];
      if (WinHttpWebSocketQueryCloseStatus(w, &st, reason, sizeof reason, &reasonSize) == NO_ERROR)
        code = st;
      break;
    } else {
      code = 1003; // text: the relay never sends any
      break;
    }
  }
  free(buf);
  set_state(ws, COOP_WS_CLOSED, code);
  return NULL;
}

bool coop_ws_send(struct coop_ws *ws, const uint8_t *data, size_t size) {
  pthread_mutex_lock(&ws->lock);
  HINTERNET w = ws->state == COOP_WS_OPEN && !ws->closing ? ws->socket : NULL;
  pthread_mutex_unlock(&ws->lock);
  if (!w)
    return false;
  pthread_mutex_lock(&ws->sendLock);
  DWORD err = WinHttpWebSocketSend(w, WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE, (PVOID)data, (DWORD)size);
  pthread_mutex_unlock(&ws->sendLock);
  if (err != NO_ERROR) {
    set_state(ws, COOP_WS_CLOSED, 1006);
    return false;
  }
  return true;
}

struct coop_ws *coop_ws_open(const char *base, const char *path) {
  struct coop_ws *ws = calloc(1, sizeof *ws);
  if (!ws)
    return NULL;
  if (!parse_base(ws, base, path)) {
    free(ws);
    return NULL;
  }
  pthread_mutex_init(&ws->lock, NULL);
  pthread_mutex_init(&ws->sendLock, NULL);
  ws->state = COOP_WS_CONNECTING;
  if (pthread_create(&ws->thread, NULL, ws_thread, ws) == 0)
    ws->started = true;
  else
    ws->state = COOP_WS_CLOSED, ws->code = 1006;
  return ws;
}

void coop_ws_close(struct coop_ws *ws) {
  if (!ws)
    return;
  pthread_mutex_lock(&ws->lock);
  ws->closing = true;
  HINTERNET w = ws->socket;
  bool open = ws->state == COOP_WS_OPEN;
  pthread_mutex_unlock(&ws->lock);
  if (w && open) {
    // A polite close, briefly; then the handles go, which ends a receive or a connect still under way.
    pthread_mutex_lock(&ws->sendLock);
    WinHttpWebSocketShutdown(w, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, NULL, 0);
    pthread_mutex_unlock(&ws->sendLock);
  }
  pthread_mutex_lock(&ws->lock);
  if (ws->socket)
    WinHttpCloseHandle(ws->socket), ws->socket = NULL;
  if (ws->request)
    WinHttpCloseHandle(ws->request), ws->request = NULL;
  if (ws->connect)
    WinHttpCloseHandle(ws->connect), ws->connect = NULL;
  if (ws->session)
    WinHttpCloseHandle(ws->session), ws->session = NULL;
  pthread_mutex_unlock(&ws->lock);
  if (ws->started)
    pthread_join(ws->thread, NULL);
  free_queue(ws->inHead);
  pthread_mutex_destroy(&ws->lock);
  pthread_mutex_destroy(&ws->sendLock);
  free(ws);
}

#else
/* ---- elsewhere: RFC 6455 over a socket, TLS from the system's libssl ---- */

/* The few OpenSSL calls TLS needs, looked up at run time: no build dependency, and a ws:// relay needs none at all. */
static struct {
  bool tried, ok;
  void *(*TLS_client_method)(void);
  void *(*SSL_CTX_new)(const void *);
  void (*SSL_CTX_free)(void *);
  void (*SSL_CTX_set_verify)(void *, int, void *);
  int (*SSL_CTX_set_default_verify_paths)(void *);
  void *(*SSL_new)(void *);
  void (*SSL_free)(void *);
  int (*SSL_set_fd)(void *, int);
  long (*SSL_ctrl)(void *, int, long, void *);
  int (*SSL_set1_host)(void *, const char *);
  int (*SSL_connect)(void *);
  int (*SSL_read)(void *, void *, int);
  int (*SSL_write)(void *, const void *, int);
  int (*SSL_pending)(const void *);
  int (*SSL_shutdown)(void *);
} tls;
static pthread_mutex_t tlsLock = PTHREAD_MUTEX_INITIALIZER;
static void *tlsCtx;

static bool tls_load(void) {
  pthread_mutex_lock(&tlsLock);
  if (!tls.tried) {
    tls.tried = true;
    static const char *const names[] = {"libssl.so.3", "libssl.so.1.1", "libssl.so"};
    void *lib = NULL;
    for (size_t i = 0; i < sizeof names / sizeof *names && !lib; i++)
      lib = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
#define SYM(name) (*(void **)&tls.name = lib ? dlsym(lib, #name) : NULL)
    bool ok = lib != NULL;
    ok = SYM(TLS_client_method) && ok;
    ok = SYM(SSL_CTX_new) && ok;
    ok = SYM(SSL_CTX_free) && ok;
    ok = SYM(SSL_CTX_set_verify) && ok;
    ok = SYM(SSL_CTX_set_default_verify_paths) && ok;
    ok = SYM(SSL_new) && ok;
    ok = SYM(SSL_free) && ok;
    ok = SYM(SSL_set_fd) && ok;
    ok = SYM(SSL_ctrl) && ok;
    ok = SYM(SSL_set1_host) && ok;
    ok = SYM(SSL_connect) && ok;
    ok = SYM(SSL_read) && ok;
    ok = SYM(SSL_write) && ok;
    ok = SYM(SSL_pending) && ok;
    ok = SYM(SSL_shutdown) && ok;
#undef SYM
    if (ok) {
      tlsCtx = tls.SSL_CTX_new(tls.TLS_client_method());
      ok = tlsCtx && tls.SSL_CTX_set_default_verify_paths(tlsCtx) == 1;
      if (ok)
        tls.SSL_CTX_set_verify(tlsCtx, 1 /* SSL_VERIFY_PEER */, NULL);
    }
    tls.ok = ok;
  }
  bool ok = tls.ok;
  pthread_mutex_unlock(&tlsLock);
  return ok;
}

static ssize_t io_read(struct coop_ws *ws, void *buf, size_t size) {
  if (ws->ssl)
    return tls.SSL_read(ws->ssl, buf, (int)size);
  ssize_t n;
  do
    n = recv(ws->fd, buf, size, 0);
  while (n < 0 && errno == EINTR);
  return n;
}

static bool io_write(struct coop_ws *ws, const void *buf, size_t size) {
  const uint8_t *p = buf;
  while (size) {
    ssize_t n;
    if (ws->ssl)
      n = tls.SSL_write(ws->ssl, p, (int)size);
    else
      do
        n = send(ws->fd, p, size, MSG_NOSIGNAL);
      while (n < 0 && errno == EINTR);
    if (n <= 0)
      return false;
    p += n, size -= (size_t)n;
  }
  return true;
}

static void base64(const uint8_t *in, size_t size, char *out) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  for (size_t i = 0; i < size; i += 3) {
    uint32_t v = (uint32_t)in[i] << 16 | (i + 1 < size ? (uint32_t)in[i + 1] << 8 : 0) | (i + 2 < size ? in[i + 2] : 0);
    out[o++] = T[v >> 18 & 63];
    out[o++] = T[v >> 12 & 63];
    out[o++] = i + 1 < size ? T[v >> 6 & 63] : '=';
    out[o++] = i + 2 < size ? T[v & 63] : '=';
  }
  out[o] = 0;
}

static int dial(const char *host, int port) {
  char service[8];
  snprintf(service, sizeof service, "%d", port);
  struct addrinfo hints = {0}, *list = NULL;
  hints.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(host, service, &hints, &list))
    return -1;
  int fd = -1;
  for (struct addrinfo *a = list; a && fd < 0; a = a->ai_next) {
    fd = socket(a->ai_family, a->ai_socktype | SOCK_CLOEXEC, a->ai_protocol);
    if (fd < 0)
      continue;
    int flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    int r = connect(fd, a->ai_addr, a->ai_addrlen);
    if (r < 0 && errno == EINPROGRESS) {
      struct pollfd p = {fd, POLLOUT, 0};
      int err = 0;
      socklen_t len = sizeof err;
      r = poll(&p, 1, 10000) == 1 && !getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) && !err ? 0 : -1;
    }
    fcntl(fd, F_SETFL, flags);
    if (r < 0) {
      close(fd);
      fd = -1;
    }
  }
  freeaddrinfo(list);
  if (fd >= 0) {
    int one = 1; // the cable's words are small and answered at once: no Nagle delay
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
    struct timeval tv = {10, 0}; // the handshakes; cleared once open
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  }
  return fd;
}

/* The upgrade: the request, then the answer's status and Sec-WebSocket-Accept. */
static bool upgrade(struct coop_ws *ws) {
  uint8_t nonce[16];
  char key[32], req[1024], expect[64], resp[8192];
  if (!coop_random(nonce, sizeof nonce))
    return false;
  base64(nonce, sizeof nonce, key);
  char hostHeader[300];
  if ((ws->secure && ws->port == 443) || (!ws->secure && ws->port == 80))
    snprintf(hostHeader, sizeof hostHeader, "%s", ws->host);
  else
    snprintf(hostHeader, sizeof hostHeader, "%s:%d", ws->host, ws->port);
  int n = snprintf(req, sizeof req,
                   "GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                   "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: %s\r\n\r\n",
                   ws->path, hostHeader, key, PRODUCT_NAME);
  if (n <= 0 || (size_t)n >= sizeof req || !io_write(ws, req, (size_t)n))
    return false;
  size_t len = 0;
  while (len < sizeof resp - 1) {
    ssize_t got = io_read(ws, resp + len, 1); // byte by byte: nothing after the blank line may be taken here
    if (got <= 0)
      return false;
    len++;
    if (len >= 4 && !memcmp(resp + len - 4, "\r\n\r\n", 4))
      break;
  }
  resp[len] = 0;
  if (strncmp(resp, "HTTP/1.1 101", 12))
    return false;
  char joined[128];
  uint8_t digest[20];
  snprintf(joined, sizeof joined, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
  coop_sha1(joined, strlen(joined), digest);
  base64(digest, 20, expect);
  for (char *line = strstr(resp, "\r\n"); line && line[2]; line = strstr(line + 2, "\r\n")) {
    const char *h = line + 2;
    if (!strncasecmp(h, "Sec-WebSocket-Accept:", 21)) {
      h += 21;
      while (*h == ' ')
        h++;
      return !strncmp(h, expect, strlen(expect)) && (h[strlen(expect)] == '\r' || h[strlen(expect)] == ' ');
    }
  }
  return false;
}

/* One frame out, masked as a client's must be. */
static bool write_frame(struct coop_ws *ws, int opcode, const uint8_t *data, size_t size) {
  uint8_t head[14], mask[4];
  size_t h = 0;
  if (!coop_random(mask, 4))
    return false;
  head[h++] = (uint8_t)(0x80 | opcode);
  if (size < 126) {
    head[h++] = (uint8_t)(0x80 | size);
  } else if (size < 65536) {
    head[h++] = 0x80 | 126;
    head[h++] = (uint8_t)(size >> 8);
    head[h++] = (uint8_t)size;
  } else {
    head[h++] = 0x80 | 127;
    for (int i = 7; i >= 0; i--)
      head[h++] = (uint8_t)((uint64_t)size >> (8 * i));
  }
  memcpy(head + h, mask, 4);
  h += 4;
  uint8_t *buf = malloc(h + size);
  if (!buf)
    return false;
  memcpy(buf, head, h);
  for (size_t i = 0; i < size; i++)
    buf[h + i] = data[i] ^ mask[i & 3];
  bool ok = io_write(ws, buf, h + size);
  free(buf);
  return ok;
}

static bool queue_out(struct coop_ws *ws, int opcode, const uint8_t *data, size_t size) {
  struct msg *m = malloc(sizeof *m + size + 1);
  if (!m)
    return false;
  m->next = NULL;
  m->size = size;
  m->data[0] = (uint8_t)opcode;
  memcpy(m->data + 1, data, size);
  pthread_mutex_lock(&ws->lock);
  bool ok = ws->state == COOP_WS_OPEN && !ws->closing && ws->outCount < MAX_QUEUED;
  if (ok) {
    if (ws->outTail)
      ws->outTail->next = m;
    else
      ws->outHead = m;
    ws->outTail = m;
    ws->outCount++;
  }
  pthread_mutex_unlock(&ws->lock);
  if (!ok) {
    free(m);
    return false;
  }
  char b = 1;
  ssize_t ignored = write(ws->wake[1], &b, 1);
  (void)ignored;
  return true;
}

bool coop_ws_send(struct coop_ws *ws, const uint8_t *data, size_t size) { return queue_out(ws, 2, data, size); }

static bool flush_out(struct coop_ws *ws) {
  for (;;) {
    pthread_mutex_lock(&ws->lock);
    struct msg *m = ws->outHead;
    if (m) {
      ws->outHead = m->next;
      if (!ws->outHead)
        ws->outTail = NULL;
      ws->outCount--;
    }
    pthread_mutex_unlock(&ws->lock);
    if (!m)
      return true;
    bool ok = write_frame(ws, m->data[0], m->data + 1, m->size);
    free(m);
    if (!ok)
      return false;
  }
}

static void *ws_thread(void *arg) {
  struct coop_ws *ws = arg;
  int code = 1006;
  uint8_t *in = NULL, *msg = NULL;
  int fd = dial(ws->host, ws->port);
  pthread_mutex_lock(&ws->lock);
  ws->fd = fd;
  bool closing = ws->closing;
  pthread_mutex_unlock(&ws->lock);
  if (fd < 0 || closing)
    goto done;
  if (ws->secure) {
    if (!tls_load()) {
      code = 1015;
      goto done;
    }
    void *ssl = tls.SSL_new(tlsCtx);
    if (!ssl)
      goto done;
    ws->ssl = ssl;
    tls.SSL_set_fd(ssl, fd);
    tls.SSL_ctrl(ssl, 55 /* SSL_CTRL_SET_TLSEXT_HOSTNAME */, 0 /* TLSEXT_NAMETYPE_host_name */, ws->host);
    if (tls.SSL_set1_host(ssl, ws->host) != 1 || tls.SSL_connect(ssl) != 1) {
      code = 1015;
      goto done;
    }
  }
  if (!upgrade(ws))
    goto done;
  struct timeval none = {0, 0};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof none);
  set_state(ws, COOP_WS_OPEN, 0);
  // Bytes read but not yet a whole frame, and the message being put together from fragments.
  size_t inCap = COOP_WS_MAX_MESSAGE + 16, inLen = 0, msgLen = 0;
  in = malloc(inCap);
  msg = malloc(COOP_WS_MAX_MESSAGE);
  if (!in || !msg)
    goto done;
  for (;;) {
    pthread_mutex_lock(&ws->lock);
    closing = ws->closing;
    pthread_mutex_unlock(&ws->lock);
    if (closing) {
      uint8_t bye[2] = {0x03, 0xE8}; // 1000
      write_frame(ws, 8, bye, 2);
      code = 1000;
      break;
    }
    if (!flush_out(ws))
      break;
    bool pending = ws->ssl && tls.SSL_pending(ws->ssl) > 0;
    if (!pending) {
      struct pollfd p[2] = {{fd, POLLIN, 0}, {ws->wake[0], POLLIN, 0}};
      if (poll(p, 2, 1000) < 0 && errno != EINTR)
        break;
      if (p[1].revents & POLLIN) {
        char drain[64];
        ssize_t ignored = read(ws->wake[0], drain, sizeof drain);
        (void)ignored;
      }
      if (!(p[0].revents & (POLLIN | POLLHUP | POLLERR)))
        continue;
    }
    if (inLen >= inCap) {
      code = 1009;
      break;
    }
    ssize_t got = io_read(ws, in + inLen, inCap - inLen);
    if (got <= 0)
      break;
    inLen += (size_t)got;
    // Every whole frame in the buffer.
    bool stop = false;
    for (;;) {
      if (inLen < 2)
        break;
      int fin = in[0] & 0x80, op = in[0] & 0x0F;
      if ((in[0] & 0x70) || (in[1] & 0x80)) { // no extensions; a server never masks
        code = 1002, stop = true;
        break;
      }
      uint64_t len = in[1] & 0x7F;
      size_t h = 2;
      if (len == 126) {
        if (inLen < 4)
          break;
        len = (uint64_t)in[2] << 8 | in[3];
        h = 4;
      } else if (len == 127) {
        if (inLen < 10)
          break;
        len = 0;
        for (int i = 0; i < 8; i++)
          len = len << 8 | in[2 + i];
        h = 10;
      }
      if (len > COOP_WS_MAX_MESSAGE) {
        code = 1009, stop = true;
        break;
      }
      if (inLen < h + len)
        break;
      const uint8_t *body = in + h;
      if (op == 8) {
        code = len >= 2 ? body[0] << 8 | body[1] : 1005;
        write_frame(ws, 8, body, len >= 2 ? 2 : 0);
        stop = true;
      } else if (op == 9) {
        if (len > 125 || !write_frame(ws, 10, body, (size_t)len))
          stop = true;
      } else if (op == 10) {
        // a pong: nothing to do
      } else if (op == 2 || op == 0) {
        if (msgLen + len > COOP_WS_MAX_MESSAGE) {
          code = 1009, stop = true;
        } else {
          memcpy(msg + msgLen, body, (size_t)len);
          msgLen += (size_t)len;
          if (fin) {
            if (msgLen && !push_in(ws, msg, msgLen))
              code = 1008, stop = true;
            msgLen = 0;
          }
        }
      } else {
        code = 1003, stop = true; // text or anything else: the relay never sends it
      }
      memmove(in, in + h + len, inLen - h - (size_t)len);
      inLen -= h + (size_t)len;
      if (stop)
        break;
    }
    if (stop)
      break;
  }
done:
  free(in);
  free(msg);
  set_state(ws, COOP_WS_CLOSED, code);
  return NULL;
}

struct coop_ws *coop_ws_open(const char *base, const char *path) {
  struct coop_ws *ws = calloc(1, sizeof *ws);
  if (!ws)
    return NULL;
  if (!parse_base(ws, base, path) || pipe(ws->wake)) {
    free(ws);
    return NULL;
  }
  fcntl(ws->wake[0], F_SETFL, O_NONBLOCK);
  fcntl(ws->wake[1], F_SETFL, O_NONBLOCK);
  fcntl(ws->wake[0], F_SETFD, FD_CLOEXEC);
  fcntl(ws->wake[1], F_SETFD, FD_CLOEXEC);
  ws->fd = -1;
  pthread_mutex_init(&ws->lock, NULL);
  ws->state = COOP_WS_CONNECTING;
  if (pthread_create(&ws->thread, NULL, ws_thread, ws) == 0)
    ws->started = true;
  else
    ws->state = COOP_WS_CLOSED, ws->code = 1006;
  return ws;
}

void coop_ws_close(struct coop_ws *ws) {
  if (!ws)
    return;
  pthread_mutex_lock(&ws->lock);
  ws->closing = true;
  int fd = ws->fd;
  bool open = ws->state == COOP_WS_OPEN;
  pthread_mutex_unlock(&ws->lock);
  char b = 1;
  ssize_t ignored = write(ws->wake[1], &b, 1);
  (void)ignored;
  if (fd >= 0 && !open)
    shutdown(fd, SHUT_RDWR); // a connect or a handshake still under way ends now
  if (ws->started)
    pthread_join(ws->thread, NULL);
  if (ws->ssl) {
    tls.SSL_shutdown(ws->ssl);
    tls.SSL_free(ws->ssl);
  }
  if (ws->fd >= 0)
    close(ws->fd);
  close(ws->wake[0]);
  close(ws->wake[1]);
  free_queue(ws->inHead);
  free_queue(ws->outHead);
  pthread_mutex_destroy(&ws->lock);
  free(ws);
}
#endif
