/* BUTTON PROMPTS (SETTINGS > CONTROLS): the help bars' A, B, X and Y as the player's controller labels the buttons
 * that do them. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_PROMPTS_H
#define POCKET_PROMPTS_H
#include <stddef.h>

enum { PROMPTS_AUTO, PROMPTS_LETTERS, PROMPTS_SHAPES, PROMPTS_STYLES };
extern const char *const PROMPTS_NAMES[PROMPTS_STYLES];
/* The kind of controller in use: none (keyboard), one lettered A at the bottom (Xbox style), one lettered B at the
 * bottom (Nintendo style; SDL numbers its buttons by position here) or one with shapes (PlayStation style). */
enum { PROMPT_PAD_NONE, PROMPT_PAD_LETTERS, PROMPT_PAD_SHAPES, PROMPT_PAD_NINTENDO };

/* What a face button is called: SDL's position (0 bottom, 1 right, 2 left, 3 top) under STYLE on a PAD; NULL = leave
 * the game's own letter (LETTERS, no controller, or not a face button). */
const char *prompts_face(int style, int pad, int sdlButton);
/* IN with each A, B, X and Y that stands as a button in a help bar ("A PLAY", "B/X DELETE") replaced by LABELS[0..3]
 * (NULL = keep it), into OUT. */
void prompts_rewrite(const char *in, char *out, size_t size, const char *const labels[4]);
#endif
