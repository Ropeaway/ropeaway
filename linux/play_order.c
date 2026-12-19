/* GPL-3.0, see ../NOTICE. PLAY ORDERS (play_order.h). */
#include "play_order.h"
#include "game_info.h"
#include "pocket_os.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void play_order_free(struct play_order *po) {
  free(po->games);
  free(po->skipped);
  memset(po, 0, sizeof *po);
}

/* S's first N bytes into OUT, spaces at both ends dropped. */
static void trimmed(const char *s, size_t n, char *out, size_t size) {
  while (n && isspace((unsigned char)*s))
    s++, n--;
  while (n && isspace((unsigned char)s[n - 1]))
    n--;
  if (n >= size)
    n = size - 1;
  // A cut never ends inside a UTF-8 letter.
  while (n && n < strlen(s) && ((unsigned char)s[n] & 0xC0) == 0x80)
    n--;
  memcpy(out, s, n);
  out[n] = 0;
}

/* LINE starts with WORD (any case) then ':': the rest, else NULL. */
static const char *field(const char *line, const char *word) {
  size_t n = strlen(word);
  return strncasecmp(line, word, n) || line[n] != ':' ? NULL : line + n + 1;
}

/* "Title | why" into TITLE and WHY. */
static void split_bar(const char *s, char *title, size_t ts, char *why, size_t ws) {
  const char *bar = strchr(s, '|');
  trimmed(s, bar ? (size_t)(bar - s) : strlen(s), title, ts);
  if (bar)
    trimmed(bar + 1, strlen(bar + 1), why, ws);
  else
    *why = 0;
}

static bool grow(struct po_game **list, int count, int *cap) {
  if (count < *cap)
    return true;
  if (count >= PO_GAMES)
    return false;
  int next = *cap ? *cap * 2 : 32;
  struct po_game *g = realloc(*list, (size_t)next * sizeof *g);
  if (!g)
    return false;
  *list = g, *cap = next;
  return true;
}

/* A game line's title without its number ("12.", "12)", "#12"), bullet ("-", "*", "•") or markdown bold. */
static const char *game_start(const char *s) {
  while (*s == ' ' || *s == '\t')
    s++;
  if (!strncmp(s, "\xe2\x80\xa2", 3)) // •
    s += 3;
  else if ((*s == '-' || *s == '*' || *s == '+') && s[1] == ' ')
    s += 2;
  const char *d = s + (*s == '#');
  if (isdigit((unsigned char)*d)) {
    while (isdigit((unsigned char)*d))
      d++;
    if (*d == '.' || *d == ')' || *d == ':')
      s = d + 1;
    else if (*s == '#' && *d == ' ')
      s = d;
  }
  while (*s == ' ' || *s == '*' || *s == '_')
    s++;
  return s;
}

static bool header(const char *line) {
  char plain[64];
  game_info_plain(line, plain, sizeof plain);
  return !strcmp(plain, "ropeawayplayorder");
}

int play_order_parse(const char *text, struct play_order *po) {
  play_order_free(po);
  if (!text)
    return 0;
  // Read from the ROPEAWAY PLAY ORDER line when there is one (a chat's words come before it).
  const char *from = text;
  for (const char *p = text; *p;) {
    const char *nl = strchr(p, '\n');
    size_t n = nl ? (size_t)(nl - p) : strlen(p);
    char line[96];
    trimmed(p, n < sizeof line - 1 ? n : sizeof line - 1, line, sizeof line);
    if (header(line)) {
      from = nl ? nl + 1 : p + n;
      break;
    }
    if (!nl)
      break;
    p = nl + 1;
  }
  int cap = 0, skipCap = 0, phase = -1;
  for (const char *p = from; *p;) {
    const char *nl = strchr(p, '\n');
    size_t n = nl ? (size_t)(nl - p) : strlen(p);
    char line[PO_TITLE + PO_WHY + 32];
    trimmed(p, n, line, sizeof line);
    p = nl ? nl + 1 : p + n;
    // Markdown a chat may add around a line: "**NAME:** x", "## PHASE: ...".
    // A line starting with # is a note, unless it's a heading holding a field ("## PHASE: x") or a number ("#4").
    bool hashed = line[0] == '#' && !isdigit((unsigned char)line[1]);
    char *l = line;
    while (*l == '#' && hashed)
      l++;
    while (*l == ' ' || *l == '*')
      l++;
    for (char *q = l; (q = strstr(q, "**")) != NULL;)
      memmove(q, q + 2, strlen(q + 2) + 1);
    if (!*l || !strncmp(l, "```", 3) || header(l))
      continue;
    if (hashed && !field(l, "NAME") && !field(l, "ABOUT") && !field(l, "PHASE") && !field(l, "SKIP"))
      continue;
    if (!strcasecmp(l, "END"))
      break;
    const char *v;
    if ((v = field(l, "NAME")) != NULL)
      trimmed(v, strlen(v), po->name, sizeof po->name);
    else if ((v = field(l, "ABOUT")) != NULL)
      trimmed(v, strlen(v), po->about, sizeof po->about);
    else if ((v = field(l, "PHASE")) != NULL) {
      if (po->phaseCount < PO_PHASES) {
        phase = po->phaseCount++;
        split_bar(v, po->phase[phase], PO_NAME, po->phaseWhy[phase], PO_WHY);
      }
    } else {
      bool skip = (v = field(l, "SKIP")) != NULL;
      struct po_game g;
      memset(&g, 0, sizeof g);
      split_bar(skip ? v : game_start(l), g.title, sizeof g.title, g.why, sizeof g.why);
      // A title in quotes or with trailing bold marks.
      size_t tl = strlen(g.title);
      while (tl && (g.title[tl - 1] == '*' || g.title[tl - 1] == '"'))
        g.title[--tl] = 0;
      if (*g.title == '"')
        memmove(g.title, g.title + 1, tl);
      game_info_plain(g.title, g.plain, sizeof g.plain);
      if (!*g.plain)
        continue;
      g.phase = phase;
      struct po_game **list = skip ? &po->skipped : &po->games;
      int *count = skip ? &po->skipCount : &po->count;
      bool twice = false;
      for (int i = 0; i < po->count && !twice; i++)
        twice = !strcmp(po->games[i].plain, g.plain);
      if (twice || !grow(list, *count, skip ? &skipCap : &cap))
        continue;
      (*list)[(*count)++] = g;
    }
  }
  return po->count;
}

static bool add(char **buf, size_t *len, size_t *cap, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
static bool add(char **buf, size_t *len, size_t *cap, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(NULL, 0, fmt, ap);
  va_end(ap);
  if (n < 0)
    return false;
  if (*len + (size_t)n + 1 > *cap) {
    size_t next = (*cap ? *cap * 2 : 4096) + (size_t)n;
    char *b = realloc(*buf, next);
    if (!b)
      return false;
    *buf = b, *cap = next;
  }
  va_start(ap, fmt);
  vsnprintf(*buf + *len, *cap - *len, fmt, ap);
  va_end(ap);
  *len += (size_t)n;
  return true;
}

char *play_order_text(const struct play_order *po) {
  char *b = NULL;
  size_t len = 0, cap = 0;
  bool ok = add(&b, &len, &cap, "ROPEAWAY PLAY ORDER\n");
  if (*po->name)
    ok = ok && add(&b, &len, &cap, "NAME: %s\n", po->name);
  if (*po->about)
    ok = ok && add(&b, &len, &cap, "ABOUT: %s\n", po->about);
  int phase = -1;
  for (int i = 0; i < po->count && ok; i++) {
    const struct po_game *g = &po->games[i];
    if (g->phase != phase && g->phase >= 0 && g->phase < po->phaseCount) {
      phase = g->phase;
      ok = *po->phaseWhy[phase] ? add(&b, &len, &cap, "PHASE: %s | %s\n", po->phase[phase], po->phaseWhy[phase])
                                : add(&b, &len, &cap, "PHASE: %s\n", po->phase[phase]);
    }
    ok = ok && (*g->why ? add(&b, &len, &cap, "%d. %s | %s\n", i + 1, g->title, g->why)
                        : add(&b, &len, &cap, "%d. %s\n", i + 1, g->title));
  }
  for (int i = 0; i < po->skipCount && ok; i++)
    ok = *po->skipped[i].why ? add(&b, &len, &cap, "SKIP: %s | %s\n", po->skipped[i].title, po->skipped[i].why)
                             : add(&b, &len, &cap, "SKIP: %s\n", po->skipped[i].title);
  ok = ok && add(&b, &len, &cap, "END\n");
  if (!ok) {
    free(b);
    return NULL;
  }
  return b;
}

int play_order_rank(const struct play_order *po, const char *const *keys, int keyCount) {
  for (int i = 0; po && i < po->count; i++)
    for (int k = 0; k < keyCount; k++)
      if (keys[k] && *keys[k] && !strcmp(po->games[i].plain, keys[k]))
        return i;
  return -1;
}

void play_order_file_name(const char *name, char *out, size_t size) {
  size_t n = 0;
  bool dash = false;
  for (const unsigned char *p = (const unsigned char *)(name ? name : ""); *p && n + 6 < size && n < 48; p++) {
    if (isalnum(*p)) {
      if (dash && n)
        out[n++] = '-';
      out[n++] = (char)tolower(*p);
      dash = false;
    } else
      dash = true;
  }
  out[n] = 0;
  snprintf(out + n, size - n, "%s", n ? ".txt" : "play-order.txt");
}

/* ---- MAKE A PLAY ORDER's questions ---- */

const struct po_question PO_QUESTIONS[] = {
    {"How the order builds up", "How should the order build up?",
     {"Save the best for last", "Best games first", "Oldest games first", "Mix it up so it never feels samey"}, 0},
    {"Phases", "Play in phases?",
     {"Phases that climb in graphics, comfort and story", "Phases by region or generation", "Phases by console",
      "No phases, one list"},
     0},
    {"What matters most", "What matters most to you?", {"Graphics", "Story", "Quality of life", "Challenge"}, 0},
    {"What matters next", "And after that?", {"Graphics", "Story", "Quality of life", "Challenge"}, 1},
    {"Fakemon (made-up creatures)", "New, made-up creatures (Fakemon)?",
     {"As few as possible", "A few are fine", "Love them", "Only official ones"}, 0},
    {"How many kinds of creatures", "How many kinds of creatures?",
     {"A smaller, older set (fewer newer generations)", "Every generation", "Doesn't matter"}, 0},
    {"Sequels and series", "Sequels and series?", {"Keep them in order", "Doesn't matter"}, 0},
    {"Unfinished games (betas, demos, episodic)", "Unfinished games (betas, demos)?",
     {"Leave them out", "Put them at the end", "Treat them like the rest"}, 0},
    {"Two games that tell the same story", "Two games that tell the same story?",
     {"Keep only the better one", "Keep both"}, 0},
    {"Close-to-original upgrades of the same region", "Several upgrades of the same region?",
     {"Only the best one for each region", "Play every one", "Skip them, new stories only"}, 0},
    {"The official games", "The official games?",
     {"Leave them out, I replay them on the side", "Mix them in", "Start with them"}, 0},
    {"Difficulty", "Difficulty?",
     {"Start easy, get harder", "Keep it easy", "Hard from the start",
      "Keep difficulty hacks out, for replays"},
     3},
    {"Consoles", "Consoles?",
     {"Two tracks: handheld games and big-screen PC games side by side", "One console at a time", "Doesn't matter"},
     0},
    {"Game length", "Game length?", {"Short games first", "Long games first", "Doesn't matter"}, 2},
    {"Games I don't have yet", "Games you don't have yet?", {"Only my games", "Also suggest games worth getting"}, 1},
};
const int PO_QUESTION_COUNT = (int)(sizeof PO_QUESTIONS / sizeof PO_QUESTIONS[0]);

void play_order_built_in_answers(int *answers) {
  for (int i = 0; i < PO_QUESTION_COUNT; i++)
    answers[i] = PO_QUESTIONS[i].builtIn;
}

static const char *s(const char *v) { return v ? v : ""; }

char *play_order_prompt(const int *answers, const char *extra, const struct po_listed *games, int count) {
  char *b = NULL;
  size_t len = 0, cap = 0;
  bool suggest = false;
  bool ok = add(&b, &len, &cap,
                "Plan the order I play my Pokemon games in. Below are my preferences, every game I can play, and the "
                "exact format your answer must use: I will paste your answer straight into the Ropeaway app.\n\n"
                "MY PREFERENCES\n");
  for (int q = 0; q < PO_QUESTION_COUNT && ok; q++) {
    int a = answers ? answers[q] : -1;
    const char *opt = a >= 0 && a < PO_OPTIONS ? PO_QUESTIONS[q].options[a] : NULL;
    if (q == PO_QUESTION_COUNT - 1)
      suggest = a == 1;
    ok = add(&b, &len, &cap, "- %s: %s\n", PO_QUESTIONS[q].topic, opt ? opt : "no preference");
  }
  if (ok && extra && *extra)
    ok = add(&b, &len, &cap, "- Also: %s\n", extra);
  ok = ok && add(&b, &len, &cap,
                 "\nHOW TO BUILD IT\n"
                 "1. Follow my preferences. Where they don't decide, use what you know about each game: its graphics, "
                 "story, quality of life, difficulty, how finished it is and how many made-up creatures it has.\n"
                 "2. Copy each title exactly as MY GAMES writes it.\n"
                 "3. Give every game one short reason (under 20 words) for its place.\n"
                 "4. If I asked for phases, start each phase with a PHASE line (at most 10 phases).\n"
                 "5. Put a game my preferences rule out on a SKIP line with the reason, so I know it wasn't forgotten.\n"
                 "6. Never use the | character inside a title or a reason.\n"
                 "%s\n",
                 suggest ? "7. You may add games I don't have, where they fit, with their usual English title.\n" : "");
  ok = ok && add(&b, &len, &cap,
                 "MY GAMES (title | console | kind | built on | region | status | difficulty | creatures | tags | "
                 "about)\n");
  for (int i = 0; i < count && ok; i++) {
    const struct po_listed *g = &games[i];
    // The first sentence of the write-up is enough to place a game.
    char about[200];
    const char *a = s(g->about), *dot = strstr(a, ". ");
    trimmed(a, dot ? (size_t)(dot - a + 1) : strlen(a), about, sizeof about);
    for (char *c = about; *c; c++)
      if (*c == '|' || *c == '\n')
        *c = ' ';
    ok = add(&b, &len, &cap, "- %s | %s | %s | %s | %s | %s | %s | %s | %s | %s\n", s(g->title), s(g->system),
             s(g->kind), s(g->base), s(g->region), s(g->status), s(g->difficulty), s(g->creatures), s(g->tags), about);
  }
  ok = ok && add(&b, &len, &cap,
                 "\nANSWER FORMAT\n"
                 "Reply with one plain text code block and nothing else inside it, exactly like this:\n\n"
                 "ROPEAWAY PLAY ORDER\n"
                 "NAME: <a short name for this order, under 30 letters>\n"
                 "ABOUT: <one sentence on the idea behind it>\n"
                 "PHASE: <phase name> | <what this phase is about>\n"
                 "1. <title> | <why it goes here>\n"
                 "2. <title> | <why it goes here>\n"
                 "PHASE: <next phase name> | <what this phase is about>\n"
                 "3. <title> | <why it goes here>\n"
                 "SKIP: <title> | <why it's left out>\n"
                 "END\n\n"
                 "Number the games 1, 2, 3 and on across the whole list. Leave out the PHASE lines if I didn't ask for "
                 "phases.\n");
  if (!ok) {
    free(b);
    return NULL;
  }
  return b;
}

/* ---- ASK CLAUDE NOW ---- */

char *play_order_claude_request(const char *prompt) {
  char *b = NULL;
  size_t len = 0, cap = 0;
  bool ok = add(&b, &len, &cap, "{\"model\":\"%s\",\"max_tokens\":16000,\"messages\":[{\"role\":\"user\",\"content\":\"",
                PO_CLAUDE_MODEL);
  for (const unsigned char *p = (const unsigned char *)prompt; ok && *p; p++) {
    if (*p == '"' || *p == '\\')
      ok = add(&b, &len, &cap, "\\%c", *p);
    else if (*p == '\n')
      ok = add(&b, &len, &cap, "\\n");
    else if (*p < 0x20)
      ok = add(&b, &len, &cap, "\\u%04x", *p);
    else
      ok = add(&b, &len, &cap, "%c", *p);
  }
  ok = ok && add(&b, &len, &cap, "\"}]}");
  if (!ok) {
    free(b);
    return NULL;
  }
  return b;
}

static int hex4(const char *p) {
  int v = 0;
  for (int i = 0; i < 4; i++) {
    char c = p[i];
    v <<= 4;
    if (c >= '0' && c <= '9')
      v |= c - '0';
    else if (c >= 'a' && c <= 'f')
      v |= c - 'a' + 10;
    else if (c >= 'A' && c <= 'F')
      v |= c - 'A' + 10;
    else
      return -1;
  }
  return v;
}

/* The JSON string starting at P (just past its opening quote), unescaped, malloc'd. */
static char *json_string(const char *p) {
  size_t cap = strlen(p) + 1, n = 0;
  char *out = malloc(cap);
  if (!out)
    return NULL;
  while (*p && *p != '"') {
    if (*p != '\\') {
      out[n++] = *p++;
      continue;
    }
    p++;
    char c = *p++;
    if (!c)
      break;
    if (c == 'n')
      out[n++] = '\n';
    else if (c == 't')
      out[n++] = '\t';
    else if (c == 'r')
      out[n++] = '\r';
    else if (c == 'b' || c == 'f')
      ;
    else if (c == 'u') {
      int u = hex4(p);
      if (u < 0)
        break;
      p += 4;
      if (u >= 0xD800 && u < 0xDC00 && p[0] == '\\' && p[1] == 'u') {
        int lo = hex4(p + 2);
        if (lo >= 0xDC00 && lo < 0xE000) {
          u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
          p += 6;
        }
      }
      if (u < 0x80)
        out[n++] = (char)u;
      else if (u < 0x800)
        out[n++] = (char)(0xC0 | u >> 6), out[n++] = (char)(0x80 | (u & 63));
      else if (u < 0x10000)
        out[n++] = (char)(0xE0 | u >> 12), out[n++] = (char)(0x80 | (u >> 6 & 63)), out[n++] = (char)(0x80 | (u & 63));
      else
        out[n++] = (char)(0xF0 | u >> 18), out[n++] = (char)(0x80 | (u >> 12 & 63)),
        out[n++] = (char)(0x80 | (u >> 6 & 63)), out[n++] = (char)(0x80 | (u & 63));
    } else
      out[n++] = c;
  }
  out[n] = 0;
  return out;
}

/* The string value of the first "KEY": at or after FROM, or NULL. */
static char *json_value(const char *from, const char *key) {
  char k[40];
  snprintf(k, sizeof k, "\"%s\"", key);
  for (const char *p = strstr(from, k); p; p = strstr(p + 1, k)) {
    const char *v = p + strlen(k);
    while (*v == ' ' || *v == '\n' || *v == '\r' || *v == '\t')
      v++;
    if (*v != ':')
      continue; // the word as a value ("type":"text"), not the key
    v++;
    while (*v == ' ' || *v == '\n' || *v == '\r' || *v == '\t')
      v++;
    return *v == '"' ? json_string(v + 1) : NULL;
  }
  return NULL;
}

char *play_order_claude_answer(const char *json, char *error, size_t errorSize) {
  if (error && errorSize)
    *error = 0;
  if (!json)
    return NULL;
  const char *content = strstr(json, "\"content\"");
  if (content) {
    // Every text block, in order (a long answer can come in more than one).
    char *all = NULL;
    size_t len = 0;
    for (const char *p = content; (p = strstr(p, "\"type\"")) != NULL; p++) {
      char *type = json_value(p, "type");
      bool text = type && !strcmp(type, "text");
      free(type);
      if (!text)
        continue;
      char *t = json_value(p, "text");
      if (t) {
        size_t n = strlen(t);
        char *grown = realloc(all, len + n + 1);
        if (grown) {
          memcpy(grown + len, t, n + 1);
          all = grown, len += n;
        }
        free(t);
      }
    }
    if (all)
      return all;
  }
  const char *err = strstr(json, "\"error\"");
  char *msg = err ? json_value(err, "message") : NULL;
  if (error && errorSize)
    snprintf(error, errorSize, "%s", msg ? msg : "The answer had no text in it.");
  free(msg);
  return NULL;
}

bool play_order_key_clean(const char *in, char *out, size_t size) {
  size_t n = 0;
  for (const char *p = in ? in : ""; *p && n + 1 < size; p++)
    if (!isspace((unsigned char)*p)) {
      if (!isalnum((unsigned char)*p) && *p != '-' && *p != '_')
        return false;
      out[n++] = *p;
    }
  out[n] = 0;
  return n >= 20 && n < size - 1;
}

/* ---- Where they're kept ---- */

#include "game_info_gen.h"

const char *play_order_built_in_text(void) { return GAME_PLAY_ORDER_TEXT; }

void play_order_dir(const char *root, char *out, size_t size) { snprintf(out, size, "%s/play-orders", root); }

static char *read_all(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *buf = NULL;
  size_t len = 0, cap = 0, got;
  char chunk[4096];
  while ((got = fread(chunk, 1, sizeof chunk, f)) > 0 && len < 2u << 20) {
    if (len + got + 1 > cap) {
      cap = (len + got + 1) * 2;
      char *b = realloc(buf, cap);
      if (!b) {
        free(buf);
        fclose(f);
        return NULL;
      }
      buf = b;
    }
    memcpy(buf + len, chunk, got);
    len += got;
  }
  fclose(f);
  if (buf)
    buf[len] = 0;
  return buf;
}

static bool write_all(const char *path, const char *text) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.part", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  size_t n = strlen(text);
  bool ok = fwrite(text, 1, n, f) == n;
  ok = fclose(f) == 0 && ok;
  if (!ok || !pocket_replace(tmp, path)) {
    pocket_remove(tmp);
    return false;
  }
  return true;
}

struct files_ctx {
  char (*files)[PO_FILE];
  int n, max;
};
static void each_file(const char *name, void *user) {
  struct files_ctx *c = user;
  size_t n = strlen(name);
  if (c->n >= c->max || n < 5 || n >= PO_FILE || strcasecmp(name + n - 4, ".txt") || !strcasecmp(name, "active.txt") ||
      !strcasecmp(name, "prompt.txt"))
    return;
  snprintf(c->files[c->n++], PO_FILE, "%s", name);
}
static int by_name(const void *a, const void *b) { return strcasecmp(a, b); }

int play_order_files(const char *root, char files[][PO_FILE], int max) {
  char dir[1100];
  play_order_dir(root, dir, sizeof dir);
  struct files_ctx c = {files, 0, max};
  pocket_list_dir(dir, each_file, &c);
  qsort(files, (size_t)c.n, PO_FILE, by_name);
  return c.n;
}

static bool file_ok(const char *file) {
  return file && *file && !strchr(file, '/') && !strchr(file, '\\') && strcmp(file, ".") && strcmp(file, "..");
}

bool play_order_load(const char *root, const char *file, struct play_order *po) {
  if (!file || !*file)
    return play_order_parse(GAME_PLAY_ORDER_TEXT, po) > 0;
  if (!file_ok(file))
    return false;
  char dir[1100], path[1200];
  play_order_dir(root, dir, sizeof dir);
  snprintf(path, sizeof path, "%s/%s", dir, file);
  char *text = read_all(path);
  int n = play_order_parse(text, po);
  free(text);
  if (n && !*po->name) { // a list with no NAME line goes by its file's name
    snprintf(po->name, sizeof po->name, "%s", file);
    char *dot = strrchr(po->name, '.');
    if (dot)
      *dot = 0;
  }
  return n > 0;
}

bool play_order_save(const char *root, const char *file, const struct play_order *po) {
  if (!file_ok(file))
    return false;
  char dir[1100], path[1200];
  play_order_dir(root, dir, sizeof dir);
  pocket_mkdir(dir);
  snprintf(path, sizeof path, "%s/%s", dir, file);
  char *text = play_order_text(po);
  bool ok = text && write_all(path, text);
  free(text);
  play_order_changed();
  return ok;
}

bool play_order_save_new(const char *root, const struct play_order *po, char *file, size_t size) {
  char base[PO_FILE], dir[1100], path[1200];
  play_order_file_name(po->name, base, sizeof base);
  play_order_dir(root, dir, sizeof dir);
  base[strlen(base) - 4] = 0; // without .txt
  for (int k = 1; k < 100; k++) {
    if (k == 1)
      snprintf(file, size, "%s.txt", base);
    else
      snprintf(file, size, "%s-%d.txt", base, k);
    snprintf(path, sizeof path, "%s/%s", dir, file);
    if (!pocket_exists(path))
      return play_order_save(root, file, po);
  }
  return false;
}

bool play_order_delete(const char *root, const char *file) {
  if (!file_ok(file))
    return false;
  char dir[1100], path[1200], active[PO_FILE];
  play_order_dir(root, dir, sizeof dir);
  snprintf(path, sizeof path, "%s/%s", dir, file);
  play_order_active(root, active, sizeof active);
  if (!strcmp(active, file))
    play_order_set_active(root, "");
  play_order_changed();
  return pocket_remove(path) || !pocket_exists(path);
}

void play_order_active(const char *root, char *file, size_t size) {
  char dir[1100], path[1200];
  play_order_dir(root, dir, sizeof dir);
  snprintf(path, sizeof path, "%s/active.txt", dir);
  *file = 0;
  char *text = read_all(path);
  if (text) {
    trimmed(text, strcspn(text, "\r\n"), file, size);
    free(text);
  }
  if (*file && !file_ok(file))
    *file = 0;
  if (*file) { // a file that's gone: back to the built-in order
    snprintf(path, sizeof path, "%s/%s", dir, file);
    if (!pocket_exists(path))
      *file = 0;
  }
}

bool play_order_set_active(const char *root, const char *file) {
  char dir[1100], path[1200], line[PO_FILE + 2];
  play_order_dir(root, dir, sizeof dir);
  pocket_mkdir(dir);
  snprintf(path, sizeof path, "%s/active.txt", dir);
  snprintf(line, sizeof line, "%s\n", file_ok(file) ? file : "");
  play_order_changed();
  return write_all(path, line);
}

static struct play_order current;
static bool currentRead;

const struct play_order *play_order_current(const char *root) {
  if (!currentRead) {
    char file[PO_FILE];
    play_order_active(root, file, sizeof file);
    if (!play_order_load(root, file, &current))
      play_order_load(root, "", &current);
    currentRead = true;
  }
  return &current;
}

void play_order_changed(void) { currentRead = false; }
