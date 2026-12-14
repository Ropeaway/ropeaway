/* SECOND SCREEN (second_screen.h): which requests reach the page and the state (the token check), the home-network
 * addresses, the JSON the page reads, the address's QR code, and the server itself on 127.0.0.1. */
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "battle_cards.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "qr.h"
#include "second_screen.h"
#include "second_screen_json.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TOKEN = "abcdefghijkmnpqrstuv";

static void routes(void) {
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/ HTTP/1.1", TOKEN) == SS_PAGE);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv HTTP/1.1", TOKEN) == SS_PAGE);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/state HTTP/1.1", TOKEN) == SS_STATE);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/state?t=123 HTTP/1.1", TOKEN) == SS_STATE);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/?x HTTP/1.0", TOKEN) == SS_PAGE);
  // A wrong, short, long or missing token: nothing, the same answer as any unknown path.
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuw/state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstu/state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuvw/state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET / HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET //state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /ABCDEFGHIJKMNPQRSTUV/state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/state/x HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/../state HTTP/1.1", TOKEN) == SS_NOT_FOUND);
  // Read only: any other method is turned away; a broken line is a bad request.
  assert(second_screen_route_of("POST /abcdefghijkmnpqrstuv/state HTTP/1.1", TOKEN) == SS_BAD_METHOD);
  assert(second_screen_route_of("PUT /abcdefghijkmnpqrstuv/ HTTP/1.1", TOKEN) == SS_BAD_METHOD);
  assert(second_screen_route_of("GETS /abcdefghijkmnpqrstuv/ HTTP/1.1", TOKEN) == SS_BAD_METHOD);
  assert(second_screen_route_of("GET /abcdefghijkmnpqrstuv/", TOKEN) == SS_BAD_REQUEST);
  assert(second_screen_route_of("GET", TOKEN) == SS_BAD_REQUEST);
  assert(second_screen_route_of("", TOKEN) == SS_BAD_REQUEST);
  assert(second_screen_route_of(NULL, TOKEN) == SS_BAD_REQUEST);
  // No token (the server stopped): nothing matches, not even an empty one.
  assert(second_screen_route_of("GET // HTTP/1.1", "") == SS_BAD_REQUEST);
  assert(!second_screen_token_ok("", 0, ""));
  assert(second_screen_token_ok("abc", 3, "abc"));
  assert(!second_screen_token_ok("abd", 3, "abc"));
  assert(!second_screen_token_ok("ab", 2, "abc"));
  assert(!second_screen_token_ok("abcd", 4, "abc"));
}

static void addresses(void) {
  assert(second_screen_private_ipv4(0x0A000001));  // 10.0.0.1
  assert(second_screen_private_ipv4(0xAC100001));  // 172.16.0.1
  assert(second_screen_private_ipv4(0xAC1FFFFE));  // 172.31.255.254
  assert(!second_screen_private_ipv4(0xAC200001)); // 172.32.0.1
  assert(!second_screen_private_ipv4(0xAC0F0001)); // 172.15.0.1
  assert(second_screen_private_ipv4(0xC0A80117));  // 192.168.1.23
  assert(!second_screen_private_ipv4(0xC0A90117)); // 192.169.1.23
  assert(second_screen_private_ipv4(0xA9FE0101));  // 169.254.1.1
  assert(second_screen_private_ipv4(0x7F000001));  // 127.0.0.1
  assert(!second_screen_private_ipv4(0x08080808)); // 8.8.8.8
  assert(!second_screen_private_ipv4(0x64400001)); // 100.64.0.1 (a carrier's)
}

static void tokens(void) {
  char a[SECOND_SCREEN_TOKEN + 1], b[SECOND_SCREEN_TOKEN + 1];
  assert(second_screen_new_token(a, sizeof a) && second_screen_new_token(b, sizeof b));
  assert(strlen(a) == SECOND_SCREEN_TOKEN && strcmp(a, b));
  for (const char *p = a; *p; p++)
    assert(strchr("abcdefghijkmnpqrstuvwxyz23456789", *p));
  assert(!second_screen_new_token(a, SECOND_SCREEN_TOKEN));
}

static void escapes(void) {
  char out[64];
  second_screen_json_escape("A \"B\" \\ C\n\x01", out, sizeof out);
  assert(!strcmp(out, "A \\\"B\\\" \\\\ C\\u000a\\u0001"));
  // Cut to fit: never half an escape or half a letter.
  second_screen_json_escape("ABCD\"", out, 6);
  assert(!strcmp(out, "ABCD"));
  second_screen_json_escape("AB\xC3\xA9", out, 4);
  assert(!strcmp(out, "AB"));
  second_screen_json_escape("AB\xC3\xA9", out, 5);
  assert(!strcmp(out, "AB\xC3\xA9"));
  second_screen_json_escape(NULL, out, sizeof out);
  assert(!out[0]);
}

/* Braces and brackets balance outside strings, and no raw control character is left in one. */
static void json_well_formed(const char *j) {
  int depth = 0;
  bool in = false;
  for (const char *p = j; *p; p++) {
    if (in) {
      assert((unsigned char)*p >= 0x20);
      if (*p == '\\')
        p++;
      else if (*p == '"')
        in = false;
      continue;
    }
    if (*p == '"')
      in = true;
    else if (*p == '{' || *p == '[')
      depth++;
    else if (*p == '}' || *p == ']')
      assert(--depth >= 0);
  }
  assert(!in && depth == 0);
}

static void state_json(void) {
  static uint8_t rom[0x1000];
  memcpy(rom + 0xAC, "BPEE", 4);
  struct pd_game g;
  pd_game_detect(&g, rom, sizeof rom);
  static struct pd_snapshot s;
  static char j[SECOND_SCREEN_JSON_MAX];
  // Before the game has a read: the look and ok false, nothing else.
  assert(second_screen_json(j, sizeof j, &g, &s, NULL, 1));
  json_well_formed(j);
  assert(strstr(j, "\"ok\":false") && !strstr(j, "\"party\""));
  assert(strstr(j, "\"look\":{") && strstr(j, "\"seq\":1"));

  s.valid = true;
  s.partyCount = 2;
  s.mapsec = -1;
  s.money = 4321;
  snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "EMBER \"PUP\"");
  s.party[0].species = 1;
  s.party[0].level = 31, s.party[0].hp = 0, s.party[0].maxHp = 90;
  s.party[0].moves[0] = 33, s.party[0].pp[0] = 35;
  s.party[0].hasHeldItem = true, s.party[0].heldItem = 13;
  s.party[1].species = PD_SPECIES_EGG;
  s.party[1].egg = true;
  s.bagOk = true;
  s.bag[PD_POCKET_ITEMS].count = 2;
  s.bag[PD_POCKET_ITEMS].items[0] = (struct pd_item){13, 5};
  s.bag[PD_POCKET_ITEMS].items[1] = (struct pd_item){0, 0}; // an empty slot is left out
  s.bag[PD_POCKET_BALLS].count = 1;
  s.bag[PD_POCKET_BALLS].items[0] = (struct pd_item){4, 12};
  assert(second_screen_json(j, sizeof j, &g, &s, NULL, 2));
  json_well_formed(j);
  assert(strstr(j, "\"ok\":true"));
  assert(strstr(j, "\"name\":\"EMBER \\\"PUP\\\"\"")); // the game's text, escaped
  assert(strstr(j, "\"level\":31,\"hp\":0,\"maxHp\":90"));
  assert(strstr(j, "\"status\":\"FNT\""));
  assert(strstr(j, "\"pp\":35"));
  assert(strstr(j, "\"item\":\""));
  assert(strstr(j, "\"species\":\"EGG\"") && strstr(j, "\"egg\":true"));
  assert(strstr(j, "\"money\":4321"));
  assert(strstr(j, "\"q\":5") && strstr(j, "\"q\":12") && !strstr(j, "\"q\":0"));
  assert(strstr(j, "\"battle\":null"));

  // In a battle: the card's foe and moves, each with what it does.
  s.inBattle = true;
  s.battlers[PD_POS_OPPONENT_LEFT].species = 4;
  s.battlers[PD_POS_PLAYER_LEFT].species = 1;
  s.battlers[PD_POS_PLAYER_LEFT].moves[0] = 33;
  struct battle_card_info card = {.level = 7, .hp = 10, .maxHp = 20, .moves = 1, .pct = {200}};
  snprintf(card.foe, sizeof card.foe, "Cinderkit");
  snprintf(card.move[0], sizeof card.move[0], "Splash Kick");
  snprintf(card.hint, sizeof card.hint, "Catch: good odds");
  assert(second_screen_json(j, sizeof j, &g, &s, &card, 3));
  json_well_formed(j);
  assert(strstr(j, "\"battle\":{\"foe\":\"Cinderkit\",\"level\":7,\"hp\":10,\"maxHp\":20,\"wild\":true"));
  assert(strstr(j, "\"n\":\"Splash Kick\",\"pct\":200"));
  assert(strstr(j, "\"hint\":\"Catch: good odds\""));
  // A double battle: the card says nothing (as the full-screen cards), the page sends you to the companion.
  card.foe[0] = 0;
  assert(second_screen_json(j, sizeof j, &g, &s, &card, 4));
  assert(strstr(j, "\"battle\":{\"double\":true}"));

  // Too small a buffer: the short form, or nothing at all.
  static char small[200];
  size_t n = second_screen_json(small, sizeof small, &g, &s, &card, 5);
  assert(n == 0 || (strstr(small, "\"ok\":false") && n == strlen(small)));
  assert(second_screen_json(small, 10, &g, &s, &card, 5) == 0);
}

/* The format bits of a QR code are level M's with its mask, and read the same in both copies. */
static int format_at(const struct qr_code *q, bool second) {
  int bits = 0, n = q->size;
  for (int i = 0; i < 15; i++) {
    int x, y;
    if (!second) {
      if (i <= 5) x = 8, y = i;
      else if (i == 6) x = 8, y = 7;
      else if (i == 7) x = 8, y = 8;
      else if (i == 8) x = 7, y = 8;
      else x = 14 - i, y = 8;
    } else if (i < 8) {
      x = n - 1 - i, y = 8;
    } else {
      x = 8, y = n - 15 + i;
    }
    bits |= q->dark[y][x] << i;
  }
  return bits;
}
static void qr(void) {
  struct qr_code q;
  const char *url = "http://192.168.100.200:65535/abcdefghijkmnpqrstuv/";
  assert(qr_encode(url, &q));
  assert(q.version == 4 && q.size == 33); // 50 bytes: version 4 at level M
  assert(q.mask >= 0 && q.mask < 8);
  // The three finders: a dark ring, a light ring, a dark 3x3 heart.
  int corners[3][2] = {{3, 3}, {q.size - 4, 3}, {3, q.size - 4}};
  for (int k = 0; k < 3; k++)
    for (int dy = -3; dy <= 3; dy++)
      for (int dx = -3; dx <= 3; dx++) {
        int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
        assert(q.dark[corners[k][1] + dy][corners[k][0] + dx] == (d != 2));
      }
  for (int i = 8; i < q.size - 8; i++)
    assert(q.dark[6][i] == (i % 2 == 0) && q.dark[i][6] == (i % 2 == 0));
  assert(q.dark[q.size - 8][8]); // the dark module
  int data = 0 << 3 | q.mask, rem = data;
  for (int i = 0; i < 10; i++)
    rem = (rem << 1) ^ ((rem >> 9) * 0x537);
  int want = (data << 10 | rem) ^ 0x5412;
  assert(format_at(&q, false) == want && format_at(&q, true) == want);
  // Short text, version 1; the longest that fits, version 9; longer, none.
  assert(qr_encode("HI", &q) && q.version == 1 && q.size == 21);
  char longest[QR_MAX_TEXT + 2];
  memset(longest, 'a', QR_MAX_TEXT);
  longest[QR_MAX_TEXT] = 0;
  assert(qr_encode(longest, &q) && q.version == 9);
  longest[QR_MAX_TEXT] = 'a', longest[QR_MAX_TEXT + 1] = 0;
  assert(!qr_encode(longest, &q));
}

/* GET PATH from 127.0.0.1:PORT: the status code, the body into BODY. */
static int fetch(int port, const char *request, char *body, size_t size) {
#ifdef _WIN32
  SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
#else
  int s = socket(AF_INET, SOCK_STREAM, 0);
#endif
  struct sockaddr_in to = {0};
  to.sin_family = AF_INET;
  to.sin_port = htons((unsigned short)port);
  to.sin_addr.s_addr = htonl(0x7F000001);
  assert(!connect(s, (struct sockaddr *)&to, sizeof to));
  send(s, request, (int)strlen(request), 0);
  static char all[128 * 1024];
  size_t got = 0;
  for (;;) {
    int n = (int)recv(s, all + got, (int)(sizeof all - 1 - got), 0);
    if (n <= 0)
      break;
    got += (size_t)n;
  }
  all[got] = 0;
#ifdef _WIN32
  closesocket(s);
#else
  close(s);
#endif
  int code = 0;
  sscanf(all, "HTTP/1.1 %d", &code);
  const char *b = strstr(all, "\r\n\r\n");
  snprintf(body, size, "%s", b ? b + 4 : "");
  if (code == 200)
    assert(strstr(all, "Cache-Control: no-store") && strstr(all, "Content-Security-Policy:"));
  return code;
}

static void server(void) {
#ifdef _WIN32
  _putenv("POCKET_SECOND_SCREEN_LOOPBACK=1");
#else
  setenv("POCKET_SECOND_SCREEN_LOOPBACK", "1", 1);
#endif
  char url[SECOND_SCREEN_URL];
  const char *why = NULL;
  assert(!second_screen_running());
  assert(second_screen_start(url, sizeof url, &why));
  assert(second_screen_running() && !*why);
  int port = 0;
  char tok[SECOND_SCREEN_TOKEN + 1] = "";
  assert(sscanf(url, "http://127.0.0.1:%d/%20[a-z0-9]/", &port, tok) == 2 && port > 0);
  assert(strlen(tok) == SECOND_SCREEN_TOKEN);
  // Started again while it runs: the same address.
  char again[SECOND_SCREEN_URL];
  assert(second_screen_start(again, sizeof again, NULL) && !strcmp(again, url));

  static char body[128 * 1024];
  char req[256];
  snprintf(req, sizeof req, "GET /%s/ HTTP/1.1\r\nHost: x\r\n\r\n", tok);
  assert(fetch(port, req, body, sizeof body) == 200);
  assert(strstr(body, "<!DOCTYPE html>") && strstr(body, "WAITING FOR THE GAME"));
  snprintf(req, sizeof req, "GET /%s/state HTTP/1.1\r\n\r\n", tok);
  assert(fetch(port, req, body, sizeof body) == 200 && !strcmp(body, "{}"));
  second_screen_publish("{\"v\":1,\"ok\":false}");
  assert(fetch(port, req, body, sizeof body) == 200 && !strcmp(body, "{\"v\":1,\"ok\":false}"));
  assert(second_screen_viewers() == 1);
  // A wrong token, another path, another method: no page and no state.
  assert(fetch(port, "GET /aaaaaaaaaaaaaaaaaaaa/state HTTP/1.1\r\n\r\n", body, sizeof body) == 404);
  assert(!strstr(body, "ok"));
  assert(fetch(port, "GET / HTTP/1.1\r\n\r\n", body, sizeof body) == 404);
  snprintf(req, sizeof req, "POST /%s/state HTTP/1.1\r\nContent-Length: 0\r\n\r\n", tok);
  assert(fetch(port, req, body, sizeof body) == 405);
  assert(fetch(port, "nonsense\r\n\r\n", body, sizeof body) == 400);

  // Stopped: nothing listens there any more, and a start after it gets a new token.
  second_screen_stop();
  assert(!second_screen_running());
  assert(second_screen_start(again, sizeof again, NULL) && strcmp(again, url));
  second_screen_stop();
  second_screen_stop(); // twice is fine
}

int main(void) {
  routes();
  addresses();
  tokens();
  escapes();
  state_json();
  qr();
  server();
  puts("second screen ok");
  return 0;
}
