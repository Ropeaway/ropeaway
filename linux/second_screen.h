/* SECOND SCREEN (the companion's SETTINGS > COMPANION): the companion's PARTY, BAG, GUIDE and battle card on a phone or
 * tablet's browser on the same network. A small plain-HTTP server on a thread of its own, bound to this computer's
 * home-network address only (a free port), answers only at a path with a random token: the page (built in) and the
 * state it shows, as JSON the game's loop hands over twice a second. Read only: nothing the phone sends changes the
 * game. No outside service, no account. Stopped when the setting goes off or the game closes.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_SECOND_SCREEN_H
#define POCKET_SECOND_SCREEN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SECOND_SCREEN_TOKEN 20 // characters
#define SECOND_SCREEN_URL 96
#define SECOND_SCREEN_JSON_MAX (64 * 1024)

/* Starts the server (a no-op when it runs already): true with the address to open in *url ("http://IP:PORT/TOKEN/"),
 * false when there's no home network to serve on (*why says so, upper case, for the SETTINGS row) or the port can't
 * be opened. POCKET_SECOND_SCREEN_LOOPBACK=1 serves on 127.0.0.1 instead (tests). */
bool second_screen_start(char *url, size_t urlSize, const char **why);
/* Stops it and forgets the token (a no-op when it isn't running). */
void second_screen_stop(void);
bool second_screen_running(void);
/* The JSON the page shows from now on (copied). */
void second_screen_publish(const char *json);
/* Phones that asked in the last few seconds (SETTINGS says so). */
int second_screen_viewers(void);

/* What a request asks for (the parts the tests check). */
enum second_screen_route { SS_NOT_FOUND, SS_PAGE, SS_STATE, SS_BAD_METHOD, SS_BAD_REQUEST };
/* REQUEST: its first line ("GET /path HTTP/1.1"); TOKEN: the server's. Only GET, only the token's own paths. */
enum second_screen_route second_screen_route_of(const char *request, const char *token);
/* The token check alone: the same time whatever matches (no leak of how much of it was right). */
bool second_screen_token_ok(const char *given, size_t givenLen, const char *token);
/* Home-network IPv4 addresses (10/8, 172.16/12, 192.168/16, 169.254/16, and 127/8), host byte order. */
bool second_screen_private_ipv4(uint32_t address);
/* A fresh token: SECOND_SCREEN_TOKEN letters and digits from the system's random source, NUL-ended. */
bool second_screen_new_token(char *out, size_t size);
/* A JSON string's inside: quotes, backslashes and control characters escaped; cut to fit, never mid-escape. */
void second_screen_json_escape(const char *s, char *out, size_t size);

#ifdef __cplusplus
}
#endif
#endif
