/* BUTTON PROMPTS (prompts.h). GPL-3.0, see ../NOTICE. */
#include "prompts.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

const char *const PROMPTS_NAMES[PROMPTS_STYLES] = {"AUTO", "LETTERS", "SHAPES"};

const char *prompts_face(int style, int pad, int sdlButton) {
  static const char *const LETTERS[4] = {"A", "B", "X", "Y"}, *const NINTENDO[4] = {"B", "A", "Y", "X"};
  static const char *const SHAPES[4] = {"\xC3\x97", "\xE2\x97\x8B", "\xE2\x96\xA1", "\xE2\x96\xB3"}; // × ○ □ △
  if (sdlButton < 0 || sdlButton > 3 || style == PROMPTS_LETTERS || pad == PROMPT_PAD_NONE)
    return NULL;
  if (style == PROMPTS_SHAPES || pad == PROMPT_PAD_SHAPES)
    return SHAPES[sdlButton];
  return pad == PROMPT_PAD_NINTENDO ? NINTENDO[sdlButton] : LETTERS[sdlButton];
}

static bool upper(char c) { return c >= 'A' && c <= 'Z'; }

void prompts_rewrite(const char *in, char *out, size_t size, const char *const labels[4]) {
  size_t o = 0;
  if (!size)
    return;
  for (size_t i = 0; in[i] && o + 1 < size;) {
    // A button stands alone: at the start or after a space or '/', and followed by a space, '/' or the end.
    char ch = in[i];
    int k = ch == 'A' ? 0 : ch == 'B' ? 1 : ch == 'X' ? 2 : ch == 'Y' ? 3 : -1;
    bool before = i == 0 || in[i - 1] == ' ' || in[i - 1] == '/';
    char next = in[i + 1];
    bool after = next == 0 || next == '/' || (next == ' ' && (in[i + 2] == ' ' || upper(in[i + 2])));
    if (k >= 0 && before && after && labels[k]) {
      size_t n = strlen(labels[k]);
      if (o + n >= size)
        break;
      memcpy(out + o, labels[k], n);
      o += n;
      i++;
      continue;
    }
    out[o++] = in[i++];
  }
  out[o] = 0;
}
