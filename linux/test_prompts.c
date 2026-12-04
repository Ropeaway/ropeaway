/* BUTTON PROMPTS (prompts.h): which label each face button gets, and the help bars rewritten with them. */
#include "prompts.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  // LETTERS, or no controller: the game's own letters stay.
  assert(!prompts_face(PROMPTS_LETTERS, PROMPT_PAD_SHAPES, 0));
  assert(!prompts_face(PROMPTS_AUTO, PROMPT_PAD_NONE, 0));
  assert(!prompts_face(PROMPTS_AUTO, PROMPT_PAD_LETTERS, 7));
  // AUTO: a pad's own letters, or its shapes; SHAPES on any pad.
  assert(!strcmp(prompts_face(PROMPTS_AUTO, PROMPT_PAD_LETTERS, 1), "B"));
  assert(!strcmp(prompts_face(PROMPTS_AUTO, PROMPT_PAD_SHAPES, 0), "\xC3\x97"));
  assert(!strcmp(prompts_face(PROMPTS_SHAPES, PROMPT_PAD_LETTERS, 3), "\xE2\x96\xB3"));
  // A Nintendo-style pad: its bottom button says B, its top one X.
  assert(!strcmp(prompts_face(PROMPTS_AUTO, PROMPT_PAD_NINTENDO, 0), "B"));
  assert(!strcmp(prompts_face(PROMPTS_AUTO, PROMPT_PAD_NINTENDO, 3), "X"));

  // NINTENDO layout on a lettered pad: A is the right button (B on the pad), B the bottom one (A).
  const char *const swap[4] = {"B", "A", "Y", "X"};
  char out[200];
  prompts_rewrite("A PLAY   X OPTIONS   Y SETTINGS   START SEARCH   B QUIT", out, sizeof out, swap);
  assert(!strcmp(out, "B PLAY   Y OPTIONS   X SETTINGS   START SEARCH   A QUIT"));
  prompts_rewrite("A KEY   B/X DELETE   Y SPACE", out, sizeof out, swap);
  assert(!strcmp(out, "B KEY   A/Y DELETE   X SPACE"));
  // Words and other buttons stay: LB/RB, START, a capital A starting a sentence, SELECT.
  prompts_rewrite("LB/RB COLLECTION   A few words   SELECT", out, sizeof out, swap);
  assert(!strcmp(out, "LB/RB COLLECTION   A few words   SELECT"));
  // A button with no label kept.
  const char *const some[4] = {"\xC3\x97", NULL, NULL, NULL};
  prompts_rewrite("A PICK   B BACK", out, sizeof out, some);
  assert(!strcmp(out, "\xC3\x97 PICK   B BACK"));
  // Never past OUT.
  char small[6];
  prompts_rewrite("A PICK   B BACK", small, sizeof small, swap);
  assert(strlen(small) < sizeof small);
  puts("prompts ok");
  return 0;
}
