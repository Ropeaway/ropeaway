/* GPL-3.0, see ../NOTICE. PLAY ORDERS: the order a player means to play their games in. The built-in one
 * (gamedata/info/play_order.txt) and the player's own, made with MAKE A PLAY ORDER: a few questions, a prompt for an
 * AI chat built from the answers and the games in the library, and the chat's answer pasted back (or asked for
 * straight away with the player's own Claude key). The Android app's PlayOrders.kt reads and writes the same files;
 * its PlayOrdersTest checks the same cases as test_play_order.c.
 *
 * A play order file (UTF-8 text; what the prompt asks the chat to write):
 *
 *   ROPEAWAY PLAY ORDER
 *   NAME: Story climb
 *   ABOUT: Oldest engines first, the best stories saved for last.
 *   PHASE: Retro foundations | Simple engines, so nothing later feels like a step back.
 *   1. Light Platinum | A gentle start on a simple engine.
 *   2. Glazed | ...
 *   SKIP: Crown | Only two gyms so far.
 *   END
 *
 * Anything before the ROPEAWAY PLAY ORDER line and after END is left out (a chat's words around it, ``` fences). A
 * text without that line is read whole. A game is named by its title as the prompt lists it, or by its game info id;
 * the numbers are optional. Lines starting with # are notes. */
#ifndef POCKET_PLAY_ORDER_H
#define POCKET_PLAY_ORDER_H
#include <stdbool.h>
#include <stddef.h>

#define PO_NAME 64
#define PO_TITLE 112
#define PO_WHY 240
#define PO_PHASES 12
#define PO_GAMES 400

struct po_game {
  char title[PO_TITLE]; // as the file names it
  char plain[PO_TITLE]; // game_info_plain's form of it, what a library game is matched by
  char why[PO_WHY];
  int phase; // index in phases, -1 when the file has none before it
};

struct play_order {
  char name[PO_NAME], about[PO_WHY];
  char phase[PO_PHASES][PO_NAME], phaseWhy[PO_PHASES][PO_WHY];
  int phaseCount;
  struct po_game *games; // count of them, first to last
  int count;
  struct po_game *skipped; // SKIP: lines
  int skipCount;
};

/* TEXT read into PO (any old contents freed first). Returns how many games it lists; 0 when it lists none. */
int play_order_parse(const char *text, struct play_order *po);
void play_order_free(struct play_order *po);
/* PO as a file's text, malloc'd (NULL when out of memory). */
char *play_order_text(const struct play_order *po);
/* Where a game stands in PO, first 0, -1 when it isn't in it. KEYS: the plain names it goes by (its name in the
 * list, its game info id, title and names, each through game_info_plain). */
int play_order_rank(const struct play_order *po, const char *const *keys, int keyCount);
/* The file name (no folder) a play order called NAME is kept in: its letters and digits, "-" for the rest, ".txt"
 * ("Story climb" -> "story-climb.txt"; "play-order.txt" when nothing is left). */
void play_order_file_name(const char *name, char *out, size_t size);

/* MAKE A PLAY ORDER's questions. BUILT_IN is the answer the built-in order was made with. */
#define PO_OPTIONS 4
struct po_question {
  const char *topic;               // the prompt's words for it ("How the order builds up")
  const char *ask;                 // the screen's question
  const char *options[PO_OPTIONS]; // NULL after the last
  int builtIn;
};
extern const struct po_question PO_QUESTIONS[];
extern const int PO_QUESTION_COUNT;
/* ANSWERS: one per question (an option, or -1 for no answer): the built-in order's. */
void play_order_built_in_answers(int *answers);

/* A library game as the prompt lists it. The strings may be "" (NULL is taken as ""). */
struct po_listed {
  const char *title, *system, *kind, *base, *region, *status, *difficulty, *creatures, *tags, *about;
};
/* The prompt for an AI chat: ANSWERS (PO_QUESTION_COUNT of them), EXTRA (the player's own words, "" none) and the
 * library's GAMES. malloc'd; NULL when out of memory. */
char *play_order_prompt(const int *answers, const char *extra, const struct po_listed *games, int count);

/* ASK CLAUDE NOW with the player's own key: the Messages API request's JSON for PROMPT (malloc'd), and the answer's
 * text from its JSON (malloc'd; NULL when there's none: then *ERROR, when given, gets the API's own message). */
#define PO_CLAUDE_URL "https://api.anthropic.com/v1/messages"
#define PO_CLAUDE_MODEL "claude-sonnet-5-5"
char *play_order_claude_request(const char *prompt);
char *play_order_claude_answer(const char *json, char *error, size_t errorSize);
/* A Claude API key as pasted: trimmed of spaces and line ends; false when it doesn't look like one. */
bool play_order_key_clean(const char *in, char *out, size_t size);

/* ---- Where they're kept: DATA/play-orders, one file each; active.txt names the one in use ("" = built in). ---- */
#define PO_FILE 80
#define PO_FILES 64
/* The built-in order (gamedata/info/play_order.txt). */
const char *play_order_built_in_text(void);
/* The folder (DATA/play-orders) into OUT. */
void play_order_dir(const char *root, char *out, size_t size);
/* The .txt files there, A to Z (active.txt and prompt.txt left out); how many. */
int play_order_files(const char *root, char files[][PO_FILE], int max);
/* FILE (a name in the folder, "" = the built-in order) read into PO; false when it can't be read or lists nothing. */
bool play_order_load(const char *root, const char *file, struct play_order *po);
/* PO kept as FILE (written beside, then moved over it). */
bool play_order_save(const char *root, const char *file, const struct play_order *po);
/* PO kept under a file named from its name ("story-climb.txt", "story-climb-2.txt" when that's taken): the name in
 * FILE. */
bool play_order_save_new(const char *root, const struct play_order *po, char *file, size_t size);
bool play_order_delete(const char *root, const char *file);
/* The file in use ("" = the built-in order), and setting it. */
void play_order_active(const char *root, char *file, size_t size);
bool play_order_set_active(const char *root, const char *file);
/* The order in use, read once and kept until play_order_changed (the built-in one when its file is gone). */
const struct play_order *play_order_current(const char *root);
void play_order_changed(void);

#endif
