/* GPL-3.0, see ../NOTICE. A binary-only WebSocket client for the co-op relay (LINK PLAY > ONLINE): WinHTTP's on
 * Windows; elsewhere its own over a socket, with the system's OpenSSL (libssl, loaded when a wss:// relay is used)
 * for TLS. Each socket connects and reads on its own thread; the caller polls it from one thread and never blocks
 * on it but in coop_ws_wait. */
#ifndef COOP_WS_H
#define COOP_WS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The largest message taken; a longer one closes the socket (1009). */
#define COOP_WS_MAX_MESSAGE 131072

enum { COOP_WS_CONNECTING, COOP_WS_OPEN, COOP_WS_CLOSED };

struct coop_ws;

/* Opens BASE ("https://host[:port]" as wss, "http://..." as ws) plus PATH. NULL only when out of memory or BASE is
 * malformed. */
struct coop_ws *coop_ws_open(const char *base, const char *path);
/* CONNECTING, OPEN or CLOSED (then *CODE: the close code, 1006 for a failed or lost connection). */
int coop_ws_state(struct coop_ws *ws, int *code);
/* The next whole message into OUT: its length, or 0 when there is none (or it didn't fit: the socket then closes). */
size_t coop_ws_next(struct coop_ws *ws, uint8_t *out, size_t cap);
/* Queues one binary message; false once the socket is closed or isn't open yet. */
bool coop_ws_send(struct coop_ws *ws, const uint8_t *data, size_t size);
/* Closes it (1000) and frees it. NULL is fine. */
void coop_ws_close(struct coop_ws *ws);

/* A counter that moves whenever any socket has news (opened, a message, closed): read it before polling, then
 * coop_ws_wait(seen, ms) returns at once if it moved since, else when it does or after MS. */
unsigned coop_ws_news(void);
void coop_ws_wait(unsigned seen, int ms);

#endif
