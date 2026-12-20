/* REPEL STEPS' question (repel_ask.h): when it's asked, what it offers, when it's dropped. GPL-3.0, see ../NOTICE. */
#include <stdio.h>

#include "repel_ask.h"

static const int KINDS[REPEL_ASK_KINDS][2] = {{86, 100}, {83, 200}, {84, 250}};

int main(void) {
  int failures = 0;
#define CHECK(c, what)                                                                                                  \
  if (!(c)) {                                                                                                          \
    printf("%s\n", what);                                                                                              \
    failures++;                                                                                                        \
  }
  {
    // A Super Repel (first seen at 196) runs out with Supers and Repels held: a Super is offered once the field's free.
    struct repel_ask a = {0};
    int held[3] = {2, 1, 0};
    repel_ask_watch(&a, KINDS, 196, held, 0);
    repel_ask_watch(&a, KINDS, 1, held, 100);
    CHECK(!a.item, "offered while it still works");
    repel_ask_watch(&a, KINDS, 0, held, 200);
    CHECK(a.item == 83, "not the same kind");
    CHECK(!repel_ask_open(&a, false), "asked over the game's message");
    CHECK(repel_ask_open(&a, true) && a.selected == 1, "not asked on a free field");
    CHECK(repel_ask_answer(&a, 1) == 83 && !a.asking && !a.item, "USE ONE");
    repel_ask_watch(&a, KINDS, 0, held, 300);
    CHECK(!repel_ask_open(&a, true), "asked twice");
  }
  {
    // A Max Repel runs out with only Repels left: the weakest held. NOT NOW uses nothing.
    struct repel_ask a = {0};
    int held[3] = {3, 0, 0};
    repel_ask_watch(&a, KINDS, 240, held, 0);
    repel_ask_watch(&a, KINDS, 0, held, 50);
    CHECK(a.item == 86, "not the weakest held");
    repel_ask_open(&a, true);
    CHECK(repel_ask_answer(&a, 0) == 0 && !a.asking, "NOT NOW");
  }
  {
    // Nothing in the bag: nothing asked. A question that waits too long is dropped.
    struct repel_ask a = {0};
    int none[3] = {0, 0, 0}, some[3] = {1, 0, 0};
    repel_ask_watch(&a, KINDS, 50, none, 0);
    repel_ask_watch(&a, KINDS, 0, none, 10);
    CHECK(!repel_ask_open(&a, true), "asked with an empty bag");
    repel_ask_watch(&a, KINDS, 50, some, 20);
    repel_ask_watch(&a, KINDS, 0, some, 30);
    repel_ask_watch(&a, KINDS, 0, some, 30 + REPEL_ASK_WAIT_MS + 1);
    CHECK(!repel_ask_open(&a, true), "asked long after");
  }
  {
    // One used another way while the card's up closes it; the bag running dry under it too.
    struct repel_ask a = {0};
    int held[3] = {1, 0, 0}, none[3] = {0, 0, 0};
    repel_ask_watch(&a, KINDS, 10, held, 0);
    repel_ask_watch(&a, KINDS, 0, held, 1);
    repel_ask_open(&a, true);
    repel_ask_watch(&a, KINDS, 100, none, 2);
    CHECK(!a.asking, "card stayed after one was used");
    repel_ask_watch(&a, KINDS, 0, none, 3);
    CHECK(!repel_ask_open(&a, true), "asked with nothing left");
    repel_ask_watch(&a, KINDS, 10, held, 4);
    repel_ask_watch(&a, KINDS, 0, held, 5);
    repel_ask_open(&a, true);
    repel_ask_watch(&a, KINDS, 0, none, 6);
    CHECK(!a.asking, "card stayed with an empty bag");
  }
  printf(failures ? "repel ask: %d failures\n" : "repel ask: ok\n", failures);
  return failures != 0;
}
