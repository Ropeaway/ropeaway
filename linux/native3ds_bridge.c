/* GPL-3.0, see ../NOTICE. PLAYER: NATIVE 3DS inside the window: loading the bridge (native3ds_bridge.h). */
#include "native3ds_bridge.h"

#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

void native3ds_bridge_path(const char *dir, char *out, size_t size) {
  snprintf(out, size, "%s/" NATIVE3DS_BRIDGE_FILE, dir);
}

#ifdef _WIN32
static void *lib_open(const char *path) {
  wchar_t w[1200];
  if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, w, (int)(sizeof w / sizeof w[0])))
    return NULL;
  for (wchar_t *c = w; *c; c++)
    if (*c == L'/')
      *c = L'\\';
  // its own folder first for what it needs (the MinGW runtime beside the program)
  return (void *)LoadLibraryExW(w, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
}
static void *lib_sym(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }
static void lib_close(void *lib) { FreeLibrary((HMODULE)lib); }
#else
static void *lib_open(const char *path) { return dlopen(path, RTLD_NOW | RTLD_LOCAL); }
static void *lib_sym(void *lib, const char *name) { return dlsym(lib, name); }
static void lib_close(void *lib) { dlclose(lib); }
#endif

bool native3ds_bridge_load(struct native3ds_bridge *b, const char *path, char *why, size_t whySize) {
  memset(b, 0, sizeof *b);
  if (why && whySize)
    *why = 0;
  void *lib = lib_open(path);
  if (!lib) {
    if (why)
      snprintf(why, whySize, "%s didn't load", NATIVE3DS_BRIDGE_FILE);
    return false;
  }
  struct {
    const char *name;
    void **to;
  } calls[] = {
      {"rw_n3ds_api", (void **)&b->api},         {"rw_n3ds_audio_rate", (void **)&b->audio_rate},
      {"rw_n3ds_create", (void **)&b->create},   {"rw_n3ds_destroy", (void **)&b->destroy},
      {"rw_n3ds_frame", (void **)&b->frame},     {"rw_n3ds_screen", (void **)&b->screen},
      {"rw_n3ds_input", (void **)&b->input},     {"rw_n3ds_read", (void **)&b->read},
      {"rw_n3ds_audio", (void **)&b->audio},     {"rw_n3ds_flush", (void **)&b->flush},
      {"rw_n3ds_title", (void **)&b->title},     {"rw_n3ds_gpu", (void **)&b->gpu},
      {"rw_n3ds_error", (void **)&b->error},     {"rw_n3ds_write", (void **)&b->write},
      {"rw_n3ds_save_state", (void **)&b->save_state}, {"rw_n3ds_load_state", (void **)&b->load_state},
  };
  for (size_t i = 0; i < sizeof calls / sizeof calls[0]; i++) {
    void *f = lib_sym(lib, calls[i].name);
    if (!f) {
      if (why)
        snprintf(why, whySize, "%s has no %s", NATIVE3DS_BRIDGE_FILE, calls[i].name);
      lib_close(lib);
      memset(b, 0, sizeof *b);
      return false;
    }
    memcpy(calls[i].to, &f, sizeof f);
  }
  uint32_t api = b->api();
  if (api != NATIVE3DS_BRIDGE_API) {
    if (why)
      snprintf(why, whySize, "%s speaks API %u, this program %u", NATIVE3DS_BRIDGE_FILE, (unsigned)api,
               (unsigned)NATIVE3DS_BRIDGE_API);
    lib_close(lib);
    memset(b, 0, sizeof *b);
    return false;
  }
  b->lib = lib;
  return true;
}

void native3ds_bridge_unload(struct native3ds_bridge *b) {
  if (b->lib)
    lib_close(b->lib);
  memset(b, 0, sizeof *b);
}

void native3ds_rgba_to_argb(const uint8_t *rgba, uint32_t *argb, size_t n) {
  for (size_t i = 0; i < n; i++, rgba += 4)
    argb[i] = (uint32_t)rgba[3] << 24 | (uint32_t)rgba[0] << 16 | (uint32_t)rgba[1] << 8 | rgba[2];
}
