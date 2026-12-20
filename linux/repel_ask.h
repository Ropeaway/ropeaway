/* REPEL STEPS' question: when the HUD's count runs out and the bag holds another, "Use another?" over the game once the
 * game's own "wore off" message has closed. The same kind as the one that ran out when the bag has it, else the
 * weakest one held. Android's RepelAsk.kt is the same rules. The idea comes from FullDex (docs/CREDITS.md).
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_REPEL_ASK_H
#define POCKET_REPEL_ASK_H
#include <stdbool.h>
#include <stdint.h>

#define REPEL_ASK_KINDS 3
#define REPEL_ASK_WAIT_MS 30000u // a question not yet asked this long after it ran out is dropped

struct repel_ask {
  int last;      // the steps last seen
  int most;      // the most steps seen while this one worked (says which kind it was)
  int item;      // the one to offer (0 = nothing waiting)
  uint32_t since; // when it ran out
  bool asking;   // the card is up
  int selected;  // 0 NOT NOW, 1 USE ONE
};

/* The kind index whose steps are the smallest covering MOST (KINDS: {item, steps}, weakest first), -1 for none. */
static inline int repel_ask_kind(const int kinds[][2], int most) {
  for (int k = 0; k < REPEL_ASK_KINDS; k++)
    if (most > 0 && kinds[k][1] >= most)
      return k;
  return most > 0 ? REPEL_ASK_KINDS - 1 : -1;
}

/* The item to offer after a kind ran out: that kind if HELD (counts, the kinds' order), else the weakest held, 0 none. */
static inline int repel_ask_pick(const int kinds[][2], const int held[], int ranOut) {
  if (ranOut >= 0 && held[ranOut] > 0)
    return kinds[ranOut][0];
  for (int k = 0; k < REPEL_ASK_KINDS; k++)
    if (held[k] > 0)
      return kinds[k][0];
  return 0;
}

/* Every read of the steps (STEPS, 0 = none working) and the bag (HELD) at NOW ms: notes a run-out with one to offer. */
static inline void repel_ask_watch(struct repel_ask *a, const int kinds[][2], int steps, const int held[], uint32_t now) {
  if (steps > 0) {
    a->most = steps > a->most ? steps : a->most;
    a->item = 0; // one works again (used from the bag or the QUICK MENU): nothing to ask
    a->asking = false;
  } else if (a->last > 0) {
    a->item = repel_ask_pick(kinds, held, repel_ask_kind(kinds, a->most));
    a->since = now;
    a->most = 0;
  }
  if (a->item && !a->asking && now - a->since > REPEL_ASK_WAIT_MS)
    a->item = 0;
  if (a->asking && a->item) { // the bag ran dry under the card (a trade, a sale): nothing left to offer
    bool any = false;
    for (int k = 0; k < REPEL_ASK_KINDS; k++)
      any |= kinds[k][0] == a->item && held[k] > 0;
    if (!any)
      a->item = 0, a->asking = false;
  }
  a->last = steps;
}

/* Puts the card up when one waits and the field is free (CALM: no menu, battle, message or companion). */
static inline bool repel_ask_open(struct repel_ask *a, bool calm) {
  if (a->item && !a->asking && calm) {
    a->asking = true;
    a->selected = 1;
  }
  return a->asking;
}

/* The answer (1 USE ONE, 0 NOT NOW): the item to use, or 0. Either way the card goes and isn't asked again for this one. */
static inline int repel_ask_answer(struct repel_ask *a, int pick) {
  int item = pick == 1 ? a->item : 0;
  a->item = 0;
  a->asking = false;
  return item;
}
#endif
