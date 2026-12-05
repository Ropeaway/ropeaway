// SPDX-License-Identifier: GPL-3.0-or-later
// DISCORD STATUS (discord_rpc.c): the JSON and frames it sends, and on Linux the whole exchange with a stand-in for
// the Discord app's socket: the handshake with the application ID, the activity, the 15 second limit, the clear.
#include "discord_rpc.h"

#include <assert.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_json(void) {
    struct discord_activity a;
    memset(&a, 0, sizeof a);
    snprintf(a.details, sizeof a.details, "Emerald");
    snprintf(a.state, sizeof a.state, "ROUTE 119 \xC2\xB7 6 badges \"quoted\" \\ back\nline");
    a.start = 1764800000;
    snprintf(a.largeImage, sizeof a.largeImage, "app");
    snprintf(a.largeText, sizeof a.largeText, "Emerald");
    char json[1024];
    size_t n = discord_activity_json(json, sizeof json, 4321, &a, 7);
    assert(n == strlen(json));
    assert(!strcmp(json, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":4321,\"activity\":{\"details\":\"Emerald\","
                         "\"state\":\"ROUTE 119 \xC2\xB7 6 badges \\\"quoted\\\" \\\\ back\\u000aline\","
                         "\"timestamps\":{\"start\":1764800000},\"assets\":{\"large_image\":\"app\",\"large_text\":\"Emerald\"}}},"
                         "\"nonce\":\"7\"}"));
    // Only what's there; NULL clears.
    memset(&a, 0, sizeof a);
    snprintf(a.details, sizeof a.details, "FireRed");
    discord_activity_json(json, sizeof json, 1, &a, 8);
    assert(!strcmp(json, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":1,\"activity\":{\"details\":\"FireRed\"}},\"nonce\":\"8\"}"));
    discord_activity_json(json, sizeof json, 1, NULL, 9);
    assert(!strcmp(json, "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":1,\"activity\":null},\"nonce\":\"9\"}"));
    // A short buffer: cut, ended, and the length it needs.
    char small[16];
    size_t need = discord_activity_json(small, sizeof small, 1, NULL, 9);
    assert(need == strlen(json) && strlen(small) < sizeof small);

    discord_handshake_json(json, sizeof json, "123456789");
    assert(!strcmp(json, "{\"v\":1,\"client_id\":\"123456789\"}"));
    unsigned char frame[64];
    size_t f = discord_frame(frame, sizeof frame, 1, "{}");
    assert(f == 10 && frame[0] == 1 && frame[1] == 0 && frame[4] == 2 && frame[5] == 0 && !memcmp(frame + 8, "{}", 2));
    assert(discord_frame(frame, 9, 1, "{}") == 0);
    assert(!strcmp(pocket_discord_names[0], "OFF") && !strcmp(pocket_discord_names[2], "DETAILS"));
}

#ifndef _WIN32
#include <pthread.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static char dir[64];
static int listener = -1;
static char got[8][1024]; // the JSON of each frame the stand-in read
static int gotOps[8], gotCount;

static bool read_all(int fd, void* p, size_t n) {
    unsigned char* b = p;
    while (n) {
        ssize_t r = read(fd, b, n);
        if (r <= 0) return false;
        b += r;
        n -= (size_t) r;
    }
    return true;
}
// The Discord app: answers the handshake with READY, then reads commands until the client hangs up.
static void* server(void* arg) {
    (void) arg;
    int fd = accept(listener, NULL, NULL);
    if (fd < 0) return NULL;
    for (;;) {
        unsigned char head[8];
        if (!read_all(fd, head, 8)) break;
        uint32_t op = head[0] | head[1] << 8 | head[2] << 16 | (uint32_t) head[3] << 24;
        uint32_t len = head[4] | head[5] << 8 | head[6] << 16 | (uint32_t) head[7] << 24;
        if (len >= sizeof got[0] || gotCount >= 8) break;
        if (!read_all(fd, got[gotCount], len)) break;
        got[gotCount][len] = 0;
        gotOps[gotCount++] = (int) op;
        const char* reply = op == 0 ? "{\"cmd\":\"DISPATCH\",\"evt\":\"READY\"}" : "{\"cmd\":\"SET_ACTIVITY\"}";
        unsigned char out[128];
        size_t n = discord_frame(out, sizeof out, 1, reply);
        // The client may have hung up already (discord_close sends its last frame and goes): keep reading what it sent.
        if (write(fd, out, n) != (ssize_t) n) continue;
    }
    close(fd);
    return NULL;
}

static void test_ipc(void) {
    snprintf(dir, sizeof dir, "/tmp/pd-discord-XXXXXX");
    if (!mkdtemp(dir)) abort();
    setenv("XDG_RUNTIME_DIR", dir, 1);
    const char* dirs[4];
    assert(discord_socket_dirs(dirs, 4) == 3 && !strcmp(dirs[0], dir));

    struct discord_activity a;
    memset(&a, 0, sizeof a);
    snprintf(a.details, sizeof a.details, "Emerald");
    // No application ID: nothing tried.
    unsetenv("POCKET_DISCORD_APP_ID");
    if (!*discord_app_id()) {
        discord_presence(&a, 1000);
        assert(!discord_connected());
    }
    setenv("POCKET_DISCORD_APP_ID", "1180000000000000001", 1);
    // No Discord running: no connection, and no retry for 20 seconds.
    discord_presence(&a, 2000);
    assert(!discord_connected());

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    snprintf(addr.sun_path, sizeof addr.sun_path, "%s/discord-ipc-0", dir);
    listener = socket(AF_UNIX, SOCK_STREAM, 0);
    assert(listener >= 0 && bind(listener, (struct sockaddr*) &addr, sizeof addr) == 0 && listen(listener, 1) == 0);
    pthread_t t;
    assert(pthread_create(&t, NULL, server, NULL) == 0);
    discord_presence(&a, 5000);
    assert(!discord_connected()); // still within the 20 seconds
    discord_presence(&a, 23000);
    assert(discord_connected());
    // A change within 15 seconds waits; after, it goes.
    snprintf(a.state, sizeof a.state, "ROUTE 101");
    discord_presence(&a, 24000);
    discord_presence(&a, 39000);
    discord_close();
    pthread_join(t, NULL);
    assert(gotCount == 4);
    assert(gotOps[0] == 0 && strstr(got[0], "\"client_id\":\"1180000000000000001\""));
    assert(gotOps[1] == 1 && strstr(got[1], "\"details\":\"Emerald\"") && !strstr(got[1], "ROUTE 101"));
    assert(gotOps[2] == 1 && strstr(got[2], "\"state\":\"ROUTE 101\""));
    assert(gotOps[3] == 1 && strstr(got[3], "\"activity\":null"));
    close(listener);
    unlink(addr.sun_path);
    rmdir(dir);
}
#endif

int main(void) {
    // The fake server answers a client that may already have hung up: that is an error to it, not a signal.
#ifdef SIGPIPE
    signal(SIGPIPE, SIG_IGN);
#endif
    test_json();
#ifndef _WIN32
    test_ipc();
#endif
    puts("discord: ok");
    return 0;
}
