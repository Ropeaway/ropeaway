/* GPL-3.0, see ../NOTICE. PLAYER: NATIVE 3DS inside the window: the bridge (native3ds/bridge/, a Rust library built
 * with POCKET_ZAKURO beside the host's program) runs a game 3dsrecomp built on Zakuro's console in this process, so the
 * host draws its two screens, plays its sound and reads its memory as it does Azahar's. The library is loaded when a
 * game starts (not linked): a host without it, or with one of another API, keeps NATIVE 3DS's own window.
 *
 * One thread calls everything, a frame at a time: input, frame, screens, sound, memory reads in between. */
#ifndef POCKET_NATIVE3DS_BRIDGE_H
#define POCKET_NATIVE3DS_BRIDGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The API this host speaks (the library's rw_n3ds_api must say the same). */
#define NATIVE3DS_BRIDGE_API 1u

#ifdef _WIN32
#define NATIVE3DS_BRIDGE_FILE "ropeaway_native3ds.dll"
#elif defined(__APPLE__)
#define NATIVE3DS_BRIDGE_FILE "libropeaway_native3ds.dylib"
#else
#define NATIVE3DS_BRIDGE_FILE "libropeaway_native3ds.so"
#endif

/* rw_n3ds_create's flags. */
#define NATIVE3DS_GPU 1u /* the 3D on the GPU through Vulkan (software where it can't) */
/* rw_n3ds_frame's answers. */
enum { NATIVE3DS_FRAME, NATIVE3DS_QUIT, NATIVE3DS_FAULT, NATIVE3DS_BROKEN };
/* The 3DS's buttons as its HID reports them (rw_n3ds_input). */
enum {
  NATIVE3DS_A = 1u << 0, NATIVE3DS_B = 1u << 1, NATIVE3DS_SELECT = 1u << 2, NATIVE3DS_START = 1u << 3,
  NATIVE3DS_RIGHT = 1u << 4, NATIVE3DS_LEFT = 1u << 5, NATIVE3DS_UP = 1u << 6, NATIVE3DS_DOWN = 1u << 7,
  NATIVE3DS_R = 1u << 8, NATIVE3DS_L = 1u << 9, NATIVE3DS_X = 1u << 10, NATIVE3DS_Y = 1u << 11,
  NATIVE3DS_ZL = 1u << 14, NATIVE3DS_ZR = 1u << 15,
};

typedef struct native3ds_console native3ds_console;
/* The library's calls (native3ds/bridge/src/lib.rs says what each does). */
struct native3ds_bridge {
  void *lib;
  uint32_t (*api)(void);
  double (*audio_rate)(void);
  native3ds_console *(*create)(const char *rom, const char *library, const char *data, const char *log, uint32_t flags,
                               uint32_t scale, char *error, size_t errorSize);
  void (*destroy)(native3ds_console *c);
  int32_t (*frame)(native3ds_console *c);
  const uint8_t *(*screen)(native3ds_console *c, int32_t screen, uint32_t *w, uint32_t *h);
  void (*input)(native3ds_console *c, uint32_t buttons, float circleX, float circleY, int32_t touching, uint32_t touchX,
                uint32_t touchY);
  uint32_t (*read)(native3ds_console *c, uint32_t addr, void *out, uint32_t len);
  uint32_t (*write)(native3ds_console *c, uint32_t addr, const void *data, uint32_t len);
  const uint8_t *(*save_state)(native3ds_console *c, size_t *len);
  int32_t (*load_state)(native3ds_console *c, const uint8_t *data, size_t len);
  uint32_t (*audio)(native3ds_console *c, int16_t *out, uint32_t frames);
  int32_t (*flush)(native3ds_console *c);
  uint64_t (*title)(native3ds_console *c);
  int32_t (*gpu)(native3ds_console *c);
  const char *(*error)(native3ds_console *c);
};

/* Where the library is in DIR (the host's own folder). */
void native3ds_bridge_path(const char *dir, char *out, size_t size);
/* Loads the library at PATH into B: false with the reason in WHY (not there, a call missing, another API). */
bool native3ds_bridge_load(struct native3ds_bridge *b, const char *path, char *why, size_t whySize);
void native3ds_bridge_unload(struct native3ds_bridge *b);

/* Byte order: the bridge's RGBA picture as 0xAARRGGBB words, N pixels. */
void native3ds_rgba_to_argb(const uint8_t *rgba, uint32_t *argb, size_t n);
#endif
