/* GPL-3.0, see ../NOTICE. PLAYER: NATIVE 3DS: see native3ds.h. */
#include "native3ds.h"

#include "fulldex.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static const unsigned long long TITLES[] = {
    0x0004000000055D00ull, // X
    0x0004000000055E00ull, // Y
    0x000400000011C400ull, // Omega Ruby
    0x000400000011C500ull, // Alpha Sapphire
    0x0004000000164800ull, // Sun
    0x0004000000175E00ull, // Moon
    0x00040000001B5000ull, // Ultra Sun
    0x00040000001B5100ull, // Ultra Moon
};

bool native3ds_title(unsigned long long id) {
  for (size_t i = 0; id && i < sizeof TITLES / sizeof TITLES[0]; i++)
    if (id == TITLES[i])
      return true;
  return false;
}
bool native3ds_inside_title(unsigned long long id) {
  return id == 0x0004000000055D00ull     // X
         || id == 0x000400000011C500ull  // Alpha Sapphire (Omega Ruby waits for a dump to check it on)
         || id == 0x00040000001B5100ull; // Ultra Moon (Ultra Sun waits for a dump to check it on)
}
bool native3ds_game(const char *rom, unsigned long long *id) {
  unsigned long long t = fulldex_title_id(rom);
  if (id)
    *id = t;
  return native3ds_title(t);
}

#ifdef _WIN32
#define EXE ".exe"
#define LIB ".dll"
#else
#define EXE ""
#define LIB ".so"
#endif
bool native3ds_programs(const char *dir, char *zakuro, size_t zakuroSize, char *recomp, size_t recompSize) {
  snprintf(zakuro, zakuroSize, "%s/zakuro" EXE, dir);
  snprintf(recomp, recompSize, "%s/3dsrecomp" EXE, dir);
  return pocket_exists(zakuro) && pocket_exists(recomp);
}
void native3ds_library(const char *root, unsigned long long id, char *out, size_t size) {
  snprintf(out, size, "%s/native3ds/recompiled/%016llX" LIB, root, id);
}
void native3ds_work(const char *root, unsigned long long id, char *out, size_t size) {
  snprintf(out, size, "%s/native3ds/build/%016llX", root, id);
}
static bool on_path(const char *name) {
  const char *path = getenv("PATH");
  if (!path)
    return false;
#ifdef _WIN32
  const char sep = ';';
#else
  const char sep = ':';
#endif
  for (const char *s = path; *s;) {
    const char *e = strchr(s, sep);
    size_t n = e ? (size_t)(e - s) : strlen(s);
    if (n && n < 1000) {
      char f[1200];
      snprintf(f, sizeof f, "%.*s/%s" EXE, (int)n, s, name);
      if (pocket_exists(f) && !pocket_is_dir(f))
        return true;
    }
    if (!e)
      break;
    s = e + 1;
  }
  return false;
}
bool native3ds_compiler_found(void) {
  const char *cc = getenv("CC");
  if (cc && *cc)
    return true;
  return on_path("gcc") || on_path("clang") || on_path("cc");
}
void native3ds_zig_dir(const char *root, char *out, size_t size) {
  snprintf(out, size, "%s/native3ds/zig/zig-x86_64-windows-" NATIVE3DS_ZIG_VERSION, root);
}
bool native3ds_zig_found(const char *root, char *dir, size_t size) {
  native3ds_zig_dir(root, dir, size);
  char exe[1300];
  snprintf(exe, sizeof exe, "%s/zig" EXE, dir);
  return pocket_exists(exe);
}
bool native3ds_use_zig(const char *dir) {
  const char *old = getenv("PATH");
  size_t n = strlen(dir) + (old ? strlen(old) : 0) + 8;
  char *path = malloc(n);
  if (!path)
    return false;
#ifdef _WIN32
  snprintf(path, n, "%s;%s", dir, old ? old : "");
  for (char *c = path; *c && c < path + strlen(dir); c++)
    if (*c == '/')
      *c = '\\';
  bool ok = _putenv_s("PATH", path) == 0 && _putenv_s("CC", "zig cc") == 0;
#else
  snprintf(path, n, "%s:%s", dir, old ? old : "");
  bool ok = setenv("PATH", path, 1) == 0 && setenv("CC", "zig cc", 1) == 0;
#endif
  free(path);
  return ok;
}

void native3ds_data(const char *root, char *out, size_t size) { snprintf(out, size, "%s/native3ds/zakuro", root); }
void native3ds_save_path(const char *data, unsigned long long id, char *out, size_t size) {
  snprintf(out, size, "%s/user/savedata/%016llX/main", data, id);
}

bool native3ds_progress(const char *line, int *done, int *total) {
  int d, t;
  if (sscanf(line, "compiled %d of %d", &d, &t) != 2 || t <= 0 || d < 0)
    return false;
  *done = d;
  *total = t;
  return true;
}

/* ---- the program run ---- */
struct native3ds_proc {
  char buf[4096];
  size_t len;
  bool closed;
#ifdef _WIN32
  HANDLE process, out;
#else
  pid_t pid;
  int out;
#endif
};

/* A finished line from the buffer into LINE (a carriage return ends one too, for progress that rewrites itself). */
static bool take_line(struct native3ds_proc *p, char *line, size_t size, bool flush) {
  while (p->len && (p->buf[0] == '\n' || p->buf[0] == '\r')) { // an empty line, or the \n of a \r\n: skipped
    memmove(p->buf, p->buf + 1, p->len - 1);
    p->len--;
  }
  for (size_t i = 0; i < p->len; i++)
    if (p->buf[i] == '\n' || p->buf[i] == '\r' || (flush && i + 1 == p->len)) {
      size_t n = p->buf[i] == '\n' || p->buf[i] == '\r' ? i : i + 1;
      snprintf(line, size, "%.*s", (int)(n < size ? n : size - 1), p->buf);
      memmove(p->buf, p->buf + i + 1, p->len - i - 1);
      p->len -= i + 1;
      return true;
    }
  if (p->len == sizeof p->buf) { // a line longer than the buffer: handed over in pieces
    snprintf(line, size, "%.*s", (int)(p->len < size ? p->len : size - 1), p->buf);
    p->len = 0;
    return true;
  }
  return false;
}

#ifdef _WIN32
static wchar_t *wide(const char *s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
  wchar_t *w = n > 0 ? malloc(sizeof *w * (size_t)n) : NULL;
  if (w)
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
  return w;
}
/* One argument quoted the way CommandLineToArgvW reads it back. */
static void quote(char *cmd, size_t size, const char *arg) {
  size_t at = strlen(cmd);
  if (at + 1 < size)
    cmd[at++] = '"';
  for (const char *s = arg; *s && at + 4 < size; s++) {
    size_t slashes = 0;
    while (s[slashes] == '\\')
      slashes++;
    if (slashes && (s[slashes] == '"' || !s[slashes])) { // doubled before a quote or the closing one
      for (size_t i = 0; i < slashes * 2 && at + 4 < size; i++)
        cmd[at++] = '\\';
      s += slashes - 1;
      continue;
    }
    if (*s == '"')
      cmd[at++] = '\\';
    cmd[at++] = *s;
  }
  if (at + 2 < size)
    cmd[at++] = '"';
  cmd[at] = 0;
}
struct native3ds_proc *native3ds_start(const char *const *argv, const char *cwd, bool output) {
  struct native3ds_proc *p = calloc(1, sizeof *p);
  size_t size = 8192;
  char *cmd = calloc(1, size);
  if (!p || !cmd) {
    free(p);
    free(cmd);
    return NULL;
  }
  for (int i = 0; argv[i]; i++) {
    if (i)
      strncat(cmd, " ", size - strlen(cmd) - 1);
    quote(cmd, size, argv[i]);
  }
  HANDLE readEnd = NULL, writeEnd = NULL;
  STARTUPINFOW si = {.cb = sizeof si};
  if (output) {
    SECURITY_ATTRIBUTES sa = {.nLength = sizeof sa, .bInheritHandle = TRUE};
    if (!CreatePipe(&readEnd, &writeEnd, &sa, 0)) {
      free(p);
      free(cmd);
      return NULL;
    }
    SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = si.hStdError = writeEnd;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  }
  wchar_t *wexe = wide(argv[0]), *wcmd = wide(cmd), *wdir = cwd ? wide(cwd) : NULL;
  free(cmd);
  PROCESS_INFORMATION pi;
  memset(&pi, 0, sizeof pi);
  BOOL ok = wexe && wcmd && (!cwd || wdir) &&
            CreateProcessW(wexe, wcmd, NULL, NULL, output, output ? CREATE_NO_WINDOW : 0, NULL, wdir, &si, &pi);
  free(wexe);
  free(wcmd);
  free(wdir);
  if (writeEnd)
    CloseHandle(writeEnd);
  if (!ok) {
    if (readEnd)
      CloseHandle(readEnd);
    free(p);
    return NULL;
  }
  if (!output)
    AllowSetForegroundWindow(pi.dwProcessId);
  CloseHandle(pi.hThread);
  p->process = pi.hProcess;
  p->out = readEnd;
  p->closed = !output;
  return p;
}
int native3ds_poll(struct native3ds_proc *p, char *line, size_t size, int *code) {
  if (take_line(p, line, size, false))
    return NATIVE3DS_LINE;
  DWORD avail = 0, got = 0;
  if (!p->closed && p->len < sizeof p->buf) {
    if (!PeekNamedPipe(p->out, NULL, 0, NULL, &avail, NULL))
      p->closed = true; // the program closed its end
    else if (avail) {
      DWORD want = (DWORD)(sizeof p->buf - p->len);
      if (ReadFile(p->out, p->buf + p->len, avail < want ? avail : want, &got, NULL))
        p->len += got;
      if (take_line(p, line, size, false))
        return NATIVE3DS_LINE;
      return NATIVE3DS_RUNNING;
    }
  }
  if (WaitForSingleObject(p->process, 0) == WAIT_TIMEOUT)
    return NATIVE3DS_RUNNING;
  if (!p->closed) { // whatever it wrote last, before its end
    if (PeekNamedPipe(p->out, NULL, 0, NULL, &avail, NULL) && avail) {
      DWORD want = (DWORD)(sizeof p->buf - p->len);
      if (want && ReadFile(p->out, p->buf + p->len, avail < want ? avail : want, &got, NULL))
        p->len += got;
      return take_line(p, line, size, true) ? NATIVE3DS_LINE : NATIVE3DS_RUNNING;
    }
    p->closed = true;
  }
  if (take_line(p, line, size, true))
    return NATIVE3DS_LINE;
  DWORD c = 0;
  GetExitCodeProcess(p->process, &c);
  *code = c == 0xC000013A || c >= 0xC0000000 ? -1 : (int)c; // stopped (CTRL+C), or a crash's NTSTATUS
  return NATIVE3DS_EXITED;
}
void native3ds_kill(struct native3ds_proc *p) {
  if (p && p->process)
    TerminateProcess(p->process, 1);
}
void native3ds_free(struct native3ds_proc *p) {
  if (!p)
    return;
  if (p->out)
    CloseHandle(p->out);
  if (p->process)
    CloseHandle(p->process);
  free(p);
}
#else
struct native3ds_proc *native3ds_start(const char *const *argv, const char *cwd, bool output) {
  struct native3ds_proc *p = calloc(1, sizeof *p);
  if (!p)
    return NULL;
  int fds[2] = {-1, -1};
  if (output && pipe(fds) != 0) {
    free(p);
    return NULL;
  }
  pid_t pid = fork();
  if (pid == 0) {
    if (output) {
      dup2(fds[1], 1);
      dup2(fds[1], 2);
      close(fds[0]);
      close(fds[1]);
    }
    if (cwd && chdir(cwd) != 0)
      _exit(127);
    execv(argv[0], (char *const *)argv);
    _exit(127);
  }
  if (output)
    close(fds[1]);
  if (pid < 0) {
    if (output)
      close(fds[0]);
    free(p);
    return NULL;
  }
  p->pid = pid;
  p->out = output ? fds[0] : -1;
  p->closed = !output;
  if (output)
    fcntl(p->out, F_SETFL, fcntl(p->out, F_GETFL) | O_NONBLOCK);
  return p;
}
int native3ds_poll(struct native3ds_proc *p, char *line, size_t size, int *code) {
  if (take_line(p, line, size, false))
    return NATIVE3DS_LINE;
  if (!p->closed && p->len < sizeof p->buf) {
    ssize_t n = read(p->out, p->buf + p->len, sizeof p->buf - p->len);
    if (n > 0) {
      p->len += (size_t)n;
      return take_line(p, line, size, false) ? NATIVE3DS_LINE : NATIVE3DS_RUNNING;
    }
    if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
      p->closed = true;
  }
  if (!p->closed)
    return NATIVE3DS_RUNNING; // its output stays open while it runs
  if (take_line(p, line, size, true))
    return NATIVE3DS_LINE;
  int st = 0;
  pid_t r = waitpid(p->pid, &st, WNOHANG);
  if (r == 0 || (r < 0 && errno == EINTR))
    return NATIVE3DS_RUNNING;
  p->pid = 0;
  *code = r > 0 && WIFEXITED(st) && WEXITSTATUS(st) != 127 ? WEXITSTATUS(st) : -1;
  return NATIVE3DS_EXITED;
}
void native3ds_kill(struct native3ds_proc *p) {
  if (p && p->pid > 0)
    kill(p->pid, SIGTERM);
}
void native3ds_free(struct native3ds_proc *p) {
  if (!p)
    return;
  if (p->out >= 0)
    close(p->out);
  if (p->pid > 0)
    waitpid(p->pid, NULL, WNOHANG);
  free(p);
}
#endif

/* ---- the build's folder ---- */
struct tree_walk {
  const char *dir;
  bool ok;
};
static void tree_each(const char *name, void *user) {
  struct tree_walk *w = user;
  if (!strcmp(name, ".") || !strcmp(name, ".."))
    return;
  char p[1400];
  snprintf(p, sizeof p, "%s/%s", w->dir, name);
  if (pocket_is_dir(p)) {
    if (!native3ds_remove_tree(p))
      w->ok = false;
  } else if (!pocket_remove(p))
    w->ok = false;
}
bool native3ds_remove_tree(const char *dir) {
  if (!pocket_is_dir(dir))
    return !pocket_exists(dir);
  struct tree_walk w = {dir, true};
  pocket_list_dir(dir, tree_each, &w);
  return pocket_rmdir(dir) && w.ok;
}

/* ---- the hand-off ---- */
static void note(const char *path, bool *had, unsigned long long *hash) {
  bool ok = false;
  *hash = *path ? fulldex_hash(path, &ok) : 0;
  *had = ok;
}
/* PATH up to its last folder (no slash at the end) in OUT: false when it has none. */
static bool folder_of(const char *path, char *out, size_t size) {
  const char *a = strrchr(path, '/'), *b = strrchr(path, '\\'), *cut = a > b ? a : b;
  if (!cut || cut == path || (size_t)(cut - path) >= size)
    return false;
  memcpy(out, path, (size_t)(cut - path));
  out[cut - path] = 0;
  return true;
}
/* The save archive's format beside Zakuro's (<savedata>/<id>.format): what the game asked for when it made its save,
 * and what it reads back to check the save. A save handed in without one reads as an archive of no size and no files,
 * so the game calls it corrupted (Alpha Sapphire did). Azahar keeps the same 16 bytes beside its save folder
 * (<folder>.metadata); a save from anywhere else gets the one these games make (0x40000 bytes, a folder, a file,
 * duplicated data, n3ds_cart.cpp's write_format). Kept as it is when Zakuro has a good one. */
static bool format_in(const struct native3ds_handoff *h) {
  char dir[1100], fmt[1200], meta[1200];
  if (!folder_of(h->theirs, dir, sizeof dir))
    return false;
  snprintf(fmt, sizeof fmt, "%s.format", dir);
  unsigned char info[16] = {0x00, 0x00, 0x04, 0x00, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}, have[16];
  FILE *f = fopen(fmt, "rb");
  bool good = f && fread(have, 1, sizeof have, f) == sizeof have && (have[0] | have[1] | have[2] | have[3]);
  if (f)
    fclose(f);
  if (good)
    return true;
  if (folder_of(h->ours, dir, sizeof dir)) {
    snprintf(meta, sizeof meta, "%s.metadata", dir);
    if ((f = fopen(meta, "rb"))) {
      unsigned char azahar[16];
      if (fread(azahar, 1, sizeof azahar, f) == sizeof azahar && (azahar[0] | azahar[1] | azahar[2] | azahar[3]))
        memcpy(info, azahar, sizeof info);
      fclose(f);
    }
  }
  f = fopen(fmt, "wb");
  bool ok = f && fwrite(info, 1, sizeof info, f) == sizeof info;
  if (f && fclose(f))
    ok = false;
  return ok;
}
int native3ds_save_in(struct native3ds_handoff *h) {
  note(h->ours, &h->oursHad, &h->oursHash);
  note(h->theirs, &h->theirsHad, &h->theirsHash);
  if (!h->oursHad)
    return NATIVE3DS_IN_NONE; // nothing of ours yet: Zakuro plays its own (a new game), taken back after
  if (h->theirsHad && h->theirsHash == h->oursHash)
    return format_in(h) ? NATIVE3DS_IN_SAME : NATIVE3DS_IN_FAILED; // handed in before, maybe without its format
  char tag[200];
  snprintf(tag, sizeof tag, "%s-ropeaway", h->tag);
  if (!fulldex_backup(h->ours, h->backups, tag))
    return NATIVE3DS_IN_FAILED;
  if (h->theirsHad) {
    snprintf(tag, sizeof tag, "%s-native", h->tag);
    if (!fulldex_backup(h->theirs, h->backups, tag))
      return NATIVE3DS_IN_FAILED;
  }
  if (!fulldex_copy(h->ours, h->theirs) || !format_in(h))
    return NATIVE3DS_IN_FAILED;
  note(h->theirs, &h->theirsHad, &h->theirsHash);
  return NATIVE3DS_IN_COPIED;
}
/* Every byte the same: a save nothing was written to. */
static bool blank(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  unsigned char buf[4096];
  int first = -1;
  bool same = true;
  size_t n;
  while (same && (n = fread(buf, 1, sizeof buf, f)) > 0)
    for (size_t i = 0; i < n; i++) {
      if (first < 0)
        first = buf[i];
      if (buf[i] != first) {
        same = false;
        break;
      }
    }
  fclose(f);
  return same && first >= 0;
}
int native3ds_save_out(struct native3ds_handoff *h) {
  if (!*h->ours)
    return NATIVE3DS_OUT_NONE;
  bool ok;
  unsigned long long after = fulldex_hash(h->theirs, &ok);
  if (!ok || (h->theirsHad && after == h->theirsHash))
    return NATIVE3DS_OUT_NONE;
  char tag[200];
  snprintf(tag, sizeof tag, "%s-native", h->tag);
  if (pocket_file_size(h->theirs) < 0x10000 || blank(h->theirs)) {
    fulldex_backup(h->theirs, h->backups, tag);
    return NATIVE3DS_OUT_TOO_SMALL;
  }
  bool oursNow;
  unsigned long long now = fulldex_hash(h->ours, &oursNow);
  if (oursNow != h->oursHad || (oursNow && now != h->oursHash)) { // ours changed meanwhile: keep both
    fulldex_backup(h->theirs, h->backups, tag);
    return NATIVE3DS_OUT_BOTH_CHANGED;
  }
  if (oursNow && now == after)
    return NATIVE3DS_OUT_NONE;
  snprintf(tag, sizeof tag, "%s-ropeaway", h->tag);
  if (oursNow && !fulldex_backup(h->ours, h->backups, tag))
    return NATIVE3DS_OUT_FAILED;
  return fulldex_copy(h->theirs, h->ours) ? NATIVE3DS_OUT_COPIED : NATIVE3DS_OUT_FAILED;
}
