/* DISCORD STATUS (SETTINGS > APP): what you're playing on your Discord profile, through the Discord app's own local
 * connection (a named pipe on Windows, a socket on Linux) - the one games use, no account and no network of ours.
 * Needs a Discord application ID: POCKET_DISCORD_APP_ID at build time, or the POCKET_DISCORD_APP_ID environment
 * variable. Nothing is sent while Discord isn't running; it tries again now and then. */
#ifndef POCKET_DISCORD_RPC_H
#define POCKET_DISCORD_RPC_H

#include <stdbool.h>
#include <stddef.h>

/* DISCORD STATUS's picks (settings.discord). Stored: append only. */
enum { POCKET_DISCORD_OFF, POCKET_DISCORD_GAME, POCKET_DISCORD_DETAILS, POCKET_DISCORD_SETTINGS };
extern const char *const pocket_discord_names[POCKET_DISCORD_SETTINGS];

struct discord_activity {
  char details[128];     /* the first line: the game */
  char state[128];       /* the second: where, badges, the lead ("" = none) */
  long long start;       /* unix seconds the session started (0 = no timer) */
  char largeImage[256];  /* an art asset's key or an https link ("" = none) */
  char largeText[128];
};

/* The JSON of one SET_ACTIVITY command (a NULL activity clears it), or of the handshake. Return the length they need
 * (writing at most n - 1 bytes and a 0). */
size_t discord_activity_json(char *out, size_t n, long pid, const struct discord_activity *a, unsigned nonce);
size_t discord_handshake_json(char *out, size_t n, const char *appId);
/* A frame: 4 bytes opcode, 4 bytes length (both little-endian), then the JSON. Returns its length, 0 if it won't fit. */
size_t discord_frame(unsigned char *out, size_t n, int opcode, const char *json);

/* The application ID in use: the environment's, else the build's; "" = none (the setting says so). */
const char *discord_app_id(void);

/* Sets the activity (NULL clears it). Connects when it needs to (at most every 20 seconds while Discord isn't there)
 * and sends at most every 15 seconds, the latest wins. Call it every so often; cheap when nothing changed. */
void discord_presence(const struct discord_activity *a, unsigned nowMs);
/* Clears the activity and closes the connection (leaving a game, quitting). */
void discord_close(void);
/* Whether the last send got through (for the setting's line). */
bool discord_connected(void);

/* Where the socket lives on Linux, for the tests: the folders tried, in order, for discord-ipc-<n>. */
int discord_socket_dirs(const char *dirs[], int max);

#endif
