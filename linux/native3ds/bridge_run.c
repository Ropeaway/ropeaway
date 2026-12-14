/* GPL-3.0, see ../../NOTICE. The bridge (../native3ds_bridge.h) with no window: runs a built 3DS game some frames and
 * writes both screens as PNGs, for checking the bridge and the game's build without the host.
 *
 *   native3ds-bridge-run --check BRIDGE
 *       loads BRIDGE, checks its API and that a game that isn't there fails with a reason (the ctest, no game needed)
 *   native3ds-bridge-run BRIDGE ROM LIBRARY DATA FRAMES OUT [--keys SCRIPT] [--every N] [--cpu] [--scale N]
 *       plays ROM on LIBRARY (DATA: Zakuro's saves) FRAMES frames and writes OUT-top.png and OUT-bottom.png (with
 *       --every N, OUT-<frame>-top.png ... every N frames as well). SCRIPT is presses separated by ';', each
 *       FRAME:BUTTONS[:HOLD] or FRAME:TX,TY[:HOLD] for the stylus: BUTTONS letters A B X Y L R S(tart) E(select) and
 *       U D < > (the d-pad), HOLD frames (default 8). --cpu draws the 3D in software. Never point it at your own saves. */
#include "../native3ds_bridge.h"
#include "../../3ds/desktop/pd_png.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void) {
  struct timespec t;
  timespec_get(&t, TIME_UTC);
  return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static bool shot(struct native3ds_bridge *b, native3ds_console *c, int screen, const char *path) {
  uint32_t w = 0, h = 0;
  const uint8_t *rgba = b->screen(c, screen, &w, &h);
  if (!rgba || !w || !h)
    return false;
  uint32_t *px = malloc(sizeof *px * w * h);
  if (!px)
    return false;
  native3ds_rgba_to_argb(rgba, px, (size_t)w * h);
  bool ok = pd_png_write(path, (int)w, (int)h, px);
  free(px);
  return ok;
}

static bool shots(struct native3ds_bridge *b, native3ds_console *c, const char *out, int frame) {
  char top[1100], bottom[1100];
  if (frame < 0) {
    snprintf(top, sizeof top, "%s-top.png", out);
    snprintf(bottom, sizeof bottom, "%s-bottom.png", out);
  } else {
    snprintf(top, sizeof top, "%s-%05d-top.png", out, frame);
    snprintf(bottom, sizeof bottom, "%s-%05d-bottom.png", out, frame);
  }
  return shot(b, c, 0, top) && shot(b, c, 1, bottom);
}

/* The script's press for FRAME: buttons, and the stylus when *TOUCH. */
static uint32_t pressed(const char *script, int frame, bool *touch, uint32_t *tx, uint32_t *ty) {
  uint32_t bits = 0;
  *touch = false;
  for (const char *s = script; s && *s;) {
    int at = 0, hold = 8, used = 0;
    char what[32] = {0};
    if (sscanf(s, "%d:%31[^:;]%n", &at, what, &used) < 2)
      break;
    s += used;
    if (*s == ':') {
      int n = 0;
      if (sscanf(s + 1, "%d%n", &hold, &n) == 1)
        s += 1 + n;
    }
    if (frame >= at && frame < at + hold) {
      unsigned x, y;
      if (sscanf(what, "%u,%u", &x, &y) == 2) {
        *touch = true;
        *tx = x;
        *ty = y;
      } else
        for (const char *k = what; *k; k++)
          switch (*k) {
          case 'A': bits |= NATIVE3DS_A; break;
          case 'B': bits |= NATIVE3DS_B; break;
          case 'X': bits |= NATIVE3DS_X; break;
          case 'Y': bits |= NATIVE3DS_Y; break;
          case 'L': bits |= NATIVE3DS_L; break;
          case 'R': bits |= NATIVE3DS_R; break;
          case 'S': bits |= NATIVE3DS_START; break;
          case 'E': bits |= NATIVE3DS_SELECT; break;
          case 'U': bits |= NATIVE3DS_UP; break;
          case 'D': bits |= NATIVE3DS_DOWN; break;
          case '<': bits |= NATIVE3DS_LEFT; break;
          case '>': bits |= NATIVE3DS_RIGHT; break;
          }
    }
    while (*s && *s != ';')
      s++;
    if (*s == ';')
      s++;
  }
  return bits;
}

static int check(const char *path) {
  struct native3ds_bridge b;
  char why[300];
  if (!native3ds_bridge_load(&b, path, why, sizeof why)) {
    fprintf(stderr, "FAIL: %s\n", why);
    return 1;
  }
  int bad = 0;
  if (b.audio_rate() < 32000 || b.audio_rate() > 33000) {
    fprintf(stderr, "FAIL: sound rate %f\n", b.audio_rate());
    bad++;
  }
  char err[300] = "x";
  native3ds_console *c = b.create("no-such-game.3ds", "no-such-game.dll", NULL, NULL, 0, 1, err, sizeof err);
  if (c || !err[0] || err[0] == 'x') {
    fprintf(stderr, "FAIL: a game that isn't there: %p \"%s\"\n", (void *)c, err);
    bad++;
  }
  // NULL everywhere is safe
  if (b.frame(NULL) != NATIVE3DS_BROKEN || b.screen(NULL, 0, NULL, NULL) || b.title(NULL) || b.flush(NULL) ||
      b.read(NULL, 0x08000000, err, 4) || b.audio(NULL, NULL, 10) || !b.error(NULL) || b.error(NULL)[0]) {
    fprintf(stderr, "FAIL: a NULL console\n");
    bad++;
  }
  b.input(NULL, 0, 0, 0, 0, 0, 0);
  b.destroy(NULL);
  native3ds_bridge_unload(&b);
  if (!bad)
    printf("OK: %s (API %u), a missing game says \"%s\"\n", path, NATIVE3DS_BRIDGE_API, err);
  return bad ? 1 : 0;
}

int main(int argc, char **argv) {
  if (argc == 3 && !strcmp(argv[1], "--check"))
    return check(argv[2]);
  if (argc < 7) {
    fprintf(stderr, "usage: %s --check BRIDGE\n       %s BRIDGE ROM LIBRARY DATA FRAMES OUT [--keys SCRIPT] [--every N] "
                    "[--cpu] [--scale N] [--state-in FILE] [--state-out FILE]\n",
            argv[0], argv[0]);
    return 2;
  }
  const char *script = NULL, *stateIn = NULL, *stateOut = NULL;
  int every = 0, scale = 1;
  uint32_t flags = NATIVE3DS_GPU;
  for (int i = 7; i < argc; i++) {
    if (!strcmp(argv[i], "--keys") && i + 1 < argc)
      script = argv[++i];
    else if (!strcmp(argv[i], "--every") && i + 1 < argc)
      every = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--scale") && i + 1 < argc)
      scale = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--state-in") && i + 1 < argc) // a state to start from (a long walk once, not each run)
      stateIn = argv[++i];
    else if (!strcmp(argv[i], "--state-out") && i + 1 < argc) // the state at the end
      stateOut = argv[++i];
    else if (!strcmp(argv[i], "--cpu"))
      flags &= ~NATIVE3DS_GPU;
  }
  struct native3ds_bridge b;
  char why[600];
  if (!native3ds_bridge_load(&b, argv[1], why, sizeof why)) {
    fprintf(stderr, "%s\n", why);
    return 1;
  }
  char log[1100];
  snprintf(log, sizeof log, "%s-zakuro.log", argv[6]);
  double t0 = now_ms();
  native3ds_console *c = b.create(argv[2], argv[3], argv[4], log, flags, (uint32_t)scale, why, sizeof why);
  if (!c) {
    fprintf(stderr, "didn't start: %s\n", why);
    return 1;
  }
  printf("started %016llX in %.0f ms, the 3D on the %s\n", (unsigned long long)b.title(c), now_ms() - t0,
         b.gpu(c) ? "GPU" : "CPU");
  if (stateIn) {
    FILE *f = fopen(stateIn, "rb");
    long n = -1;
    unsigned char *buf = NULL;
    if (f && !fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) && (buf = malloc((size_t)n)) &&
        fread(buf, 1, (size_t)n, f) == (size_t)n && b.load_state(c, buf, (size_t)n))
      printf("state loaded: %s\n", stateIn);
    else {
      fprintf(stderr, "state not loaded (%s): %s\n", stateIn, b.error(c));
      return 1;
    }
    free(buf);
    fclose(f);
  }
  int frames = atoi(argv[5]), ran = 0, outcome = NATIVE3DS_FRAME;
  double start = now_ms(), slowest = 0;
  unsigned long long sound = 0;
  static int16_t pcm[2 * 4096];
  for (; ran < frames; ran++) {
    bool touch;
    uint32_t tx = 0, ty = 0;
    uint32_t bits = pressed(script, ran, &touch, &tx, &ty);
    b.input(c, bits, 0, 0, touch, tx, ty);
    double f0 = now_ms();
    outcome = b.frame(c);
    double took = now_ms() - f0;
    if (took > slowest)
      slowest = took;
    uint32_t got;
    while ((got = b.audio(c, pcm, 4096)) > 0)
      sound += got;
    if (outcome != NATIVE3DS_FRAME)
      break;
    if (every > 0 && ran % every == every - 1)
      shots(&b, c, argv[6], ran + 1);
  }
  double ms = now_ms() - start;
  printf("%d frames in %.0f ms (%.1f a second, slowest %.1f ms), %llu sound frames (%.1f s), outcome %d %s\n", ran, ms,
         ran / (ms / 1000.0), slowest, sound, sound / b.audio_rate(), outcome, b.error(c));
  // the code, the heap and the linear heap as the game sees them (the companion reads the last two)
  const uint32_t at[] = {0x00100000u, 0x08000000u, 0x14000000u, 0x30000000u};
  for (size_t i = 0; i < sizeof at / sizeof at[0]; i++) {
    unsigned char probe[16] = {0};
    uint32_t n = b.read(c, at[i], probe, sizeof probe), nonzero = 0;
    for (size_t k = 0; k < sizeof probe; k++)
      nonzero += probe[k] != 0;
    printf("memory at %08X: %u bytes read, %u not zero\n", (unsigned)at[i], (unsigned)n, (unsigned)nonzero);
  }
  if (stateOut) {
    size_t n = 0;
    const uint8_t *bytes = b.save_state(c, &n);
    FILE *f = bytes ? fopen(stateOut, "wb") : NULL;
    bool saved = f && fwrite(bytes, 1, n, f) == n;
    if (f)
      saved = !fclose(f) && saved;
    printf("state %s: %s (%zu bytes) %s\n", saved ? "saved" : "NOT saved", stateOut, n, bytes ? "" : b.error(c));
  }
  bool ok = shots(&b, c, argv[6], -1);
  printf("screens %s: %s-top.png, %s-bottom.png\n", ok ? "written" : "NOT written", argv[6], argv[6]);
  b.flush(c);
  b.destroy(c);
  native3ds_bridge_unload(&b);
  return ok && outcome != NATIVE3DS_BROKEN ? 0 : 1;
}
