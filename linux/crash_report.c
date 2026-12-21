/* GPL-3.0, see ../NOTICE. CRASH REPORTS on the desktop. See crash_report.h. */
#include "crash_report.h"

#include "pocket_os.h"

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#if defined(__GLIBC__)
#include <execinfo.h>
#endif
#endif

static bool armed;
static char crashPath[1100], crashHead[300], crashGame[1400];
static const struct bug_steps *crashSteps;
static char report[16384]; // made in the handler: no allocation there
static volatile sig_atomic_t crashing;

size_t crash_report_text(char *out, size_t size, const char *head, const char *what, const char *frames,
                         const char *game, const struct bug_steps *steps) {
  if (!size)
    return 0;
  int n = snprintf(out, size,
                   "Ropeaway closed by itself.\n\n```\n%s\nCrash: %s\nWhere:\n%sGame: %s\nLast steps:\n", head, what,
                   frames && *frames ? frames : "  (not known)\n", game && *game ? game : "none");
  size_t at = n < 0 ? 0 : (size_t)n < size ? (size_t)n : size - 1;
  if (steps && at < size)
    at += bug_steps_text(steps, out + at, size - at);
  if (steps && !steps->count && at < size)
    at += (size_t)snprintf(out + at, size - at, "  (none)\n");
  if (at < size)
    at += (size_t)snprintf(out + at, size - at, "```\n");
  return at < size ? at : size - 1;
}

/* REPORT written to the crash file, as plainly as can be: the program is in a bad way. */
static void write_report(size_t len) {
#ifdef _WIN32
  HANDLE f = CreateFileA(crashPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (f == INVALID_HANDLE_VALUE)
    return;
  DWORD wrote;
  WriteFile(f, report, (DWORD)len, &wrote, NULL);
  CloseHandle(f);
#else
  int fd = open(crashPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (fd < 0)
    return;
  ssize_t w = write(fd, report, len);
  (void)w;
  close(fd);
#endif
}

#ifdef _WIN32
/* "  ropeaway.exe+0x1a2b3c" for an address in a loaded module, else the address. */
static void frame_line(char *out, size_t size, void *addr) {
  HMODULE mod = NULL;
  char name[MAX_PATH] = "?";
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         (LPCSTR)addr, &mod) &&
      mod) {
    char full[MAX_PATH];
    if (GetModuleFileNameA(mod, full, sizeof full)) {
      const char *base = strrchr(full, '\\');
      snprintf(name, sizeof name, "%s", base ? base + 1 : full);
    }
    snprintf(out, size, "  %s+0x%llx\n", name, (unsigned long long)((uintptr_t)addr - (uintptr_t)mod));
  } else
    snprintf(out, size, "  0x%llx\n", (unsigned long long)(uintptr_t)addr);
}
static const char *exception_name(DWORD code) {
  switch (code) {
  case EXCEPTION_ACCESS_VIOLATION:
    return "access violation";
  case EXCEPTION_STACK_OVERFLOW:
    return "stack overflow";
  case EXCEPTION_INT_DIVIDE_BY_ZERO:
    return "divide by zero";
  case EXCEPTION_ILLEGAL_INSTRUCTION:
    return "illegal instruction";
  case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    return "array bounds";
  default:
    return "exception";
  }
}
static LONG WINAPI on_crash(EXCEPTION_POINTERS *e) {
  if (crashing || !armed)
    return EXCEPTION_CONTINUE_SEARCH;
  crashing = 1;
  char what[160], frames[2048] = "";
  DWORD code = e && e->ExceptionRecord ? e->ExceptionRecord->ExceptionCode : 0;
  void *at = e && e->ExceptionRecord ? e->ExceptionRecord->ExceptionAddress : NULL;
  snprintf(what, sizeof what, "%s (0x%08lx)", exception_name(code), (unsigned long)code);
  size_t used = 0;
  frame_line(frames, sizeof frames, at);
  used = strlen(frames);
  void *back[24];
  USHORT n = CaptureStackBackTrace(0, 24, back, NULL);
  for (USHORT i = 0; i < n && used + 80 < sizeof frames; i++) {
    frame_line(frames + used, sizeof frames - used, back[i]);
    used += strlen(frames + used);
  }
  write_report(crash_report_text(report, sizeof report, crashHead, what, frames, crashGame, crashSteps));
  return EXCEPTION_CONTINUE_SEARCH;
}
#else
static const int SIGNALS[] = {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};
static const char *signal_name(int sig) {
  switch (sig) {
  case SIGSEGV:
    return "SIGSEGV";
  case SIGBUS:
    return "SIGBUS";
  case SIGFPE:
    return "SIGFPE";
  case SIGILL:
    return "SIGILL";
  case SIGABRT:
    return "SIGABRT";
  default:
    return "signal";
  }
}
static void on_crash(int sig, siginfo_t *info, void *ctx) {
  (void)ctx;
  if (!crashing && armed) {
    crashing = 1;
    char what[160], frames[4096] = "";
    snprintf(what, sizeof what, "%s, address %p", signal_name(sig), info ? info->si_addr : NULL);
#if defined(__GLIBC__)
    void *back[24];
    int n = backtrace(back, 24);
    char **names = backtrace_symbols(back, n);
    size_t used = 0;
    for (int i = 0; names && i < n && used + 200 < sizeof frames; i++) {
      // The program's own path would show the home folder: the file's name and the offset alone.
      const char *s = names[i], *slash = strrchr(s, '/');
      const char *open = strchr(s, '(');
      if (slash && open && slash > open)
        slash = NULL;
      used += (size_t)snprintf(frames + used, sizeof frames - used, "  %s\n", slash ? slash + 1 : s);
    }
#endif
    write_report(crash_report_text(report, sizeof report, crashHead, what, frames, crashGame, crashSteps));
  }
  signal(sig, SIG_DFL);
  raise(sig);
}
#endif

void crash_report_arm(bool on, const char *path, const char *head, const struct bug_steps *steps) {
  if (path)
    snprintf(crashPath, sizeof crashPath, "%s", path);
  if (head)
    snprintf(crashHead, sizeof crashHead, "%s", head);
  crashSteps = steps;
  if (on == armed)
    return;
  armed = on;
#ifdef _WIN32
  SetUnhandledExceptionFilter(on ? on_crash : NULL);
#else
  for (size_t i = 0; i < sizeof SIGNALS / sizeof SIGNALS[0]; i++) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sigemptyset(&sa.sa_mask);
    if (on) {
      sa.sa_sigaction = on_crash;
      sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    } else
      sa.sa_handler = SIG_DFL;
    sigaction(SIGNALS[i], &sa, NULL);
  }
#endif
}

void crash_report_game(const char *line) { snprintf(crashGame, sizeof crashGame, "%s", line ? line : ""); }

static void last_path(const char *path, char *out, size_t size) {
  snprintf(out, size, "%s", path);
  char *slash = strrchr(out, '/'), *back = strrchr(out, '\\');
  if (back && (!slash || back > slash))
    slash = back;
  size_t at = slash ? (size_t)(slash - out + 1) : 0;
  snprintf(out + at, size - at, "crash-last.txt");
}

static bool read_text(const char *path, char *out, size_t size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  size_t n = fread(out, 1, size - 1, f);
  fclose(f);
  out[n] = 0;
  return n > 0;
}

bool crash_report_take(const char *path, char *out, size_t size) {
  if (!size || !pocket_exists(path))
    return false;
  bool ok = read_text(path, out, size);
  char last[1200];
  last_path(path, last, sizeof last);
  if (!pocket_replace(path, last))
    pocket_remove(path);
  return ok;
}

bool crash_report_last(const char *path, char *out, size_t size) {
  char last[1200];
  last_path(path, last, sizeof last);
  return size && read_text(last, out, size);
}

void crash_report_test_crash(void) {
  volatile int *nowhere = NULL;
  *nowhere = 1;
}
