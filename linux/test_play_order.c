/* PLAY ORDERS (play_order.h). The Android app's PlayOrdersTest checks the same cases. */
#include "play_order.h"
#include "game_info.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int rank_of(const struct play_order *po, const char *name) {
  char plain[PO_TITLE];
  game_info_plain(name, plain, sizeof plain);
  const char *keys[] = {plain};
  return play_order_rank(po, keys, 1);
}

int main(void) {
  struct play_order po;
  memset(&po, 0, sizeof po);

  // A chat's answer: words before and after, a code fence, markdown, numbers, phases, a skip.
  const char *answer = "Here is your order!\n\n```\nROPEAWAY PLAY ORDER\n**NAME:** Story climb\n"
                       "ABOUT: Oldest engines first.\n## PHASE: Retro foundations | Simple engines first\n"
                       "1. Pok\xc3\xa9mon Light Platinum | A gentle start\n2) **Glazed** | More regions\n"
                       "PHASE: The finale\n- Unbound (v2.1.1) | The best for last\n#4 anime_version\n"
                       "5. Glazed | listed twice\nSKIP: Crown | Only two gyms so far\nEND\n```\nEnjoy!\nNAME: not this";
  assert(play_order_parse(answer, &po) == 4);
  assert(!strcmp(po.name, "Story climb"));
  assert(!strcmp(po.about, "Oldest engines first."));
  assert(po.phaseCount == 2);
  assert(!strcmp(po.phase[0], "Retro foundations") && !strcmp(po.phaseWhy[0], "Simple engines first"));
  assert(!strcmp(po.phase[1], "The finale") && !po.phaseWhy[1][0]);
  assert(!strcmp(po.games[0].title, "Pok\xc3\xa9mon Light Platinum") && !strcmp(po.games[0].why, "A gentle start"));
  assert(!strcmp(po.games[1].title, "Glazed") && po.games[1].phase == 0);
  assert(!strcmp(po.games[2].plain, "unbound") && po.games[2].phase == 1);
  assert(!strcmp(po.games[3].plain, "animeversion"));
  assert(po.skipCount == 1 && !strcmp(po.skipped[0].title, "Crown") && !strcmp(po.skipped[0].why, "Only two gyms so far"));

  // Ranks: by the list's name, any spelling game_info_plain makes the same.
  assert(rank_of(&po, "Pokemon - Light Platinum") == 0);
  assert(rank_of(&po, "Glazed") == 1);
  assert(rank_of(&po, "Pok\xc3\xa9mon Unbound v2.1.1") == 2);
  assert(rank_of(&po, "Anime Version") == 3);
  assert(rank_of(&po, "Crown") == -1);
  assert(rank_of(&po, "Emerald") == -1);
  const char *keys[] = {"notit", "", "glazed"};
  assert(play_order_rank(&po, keys, 3) == 1);

  // Written out and read back: the same order.
  char *text = play_order_text(&po);
  assert(text && !strncmp(text, "ROPEAWAY PLAY ORDER\nNAME: Story climb\n", 38));
  assert(strstr(text, "PHASE: Retro foundations | Simple engines first\n1. Pok\xc3\xa9mon Light Platinum | A gentle start\n"));
  assert(strstr(text, "PHASE: The finale\n3. Unbound (v2.1.1) | The best for last\n4. anime_version\n"));
  assert(strstr(text, "SKIP: Crown | Only two gyms so far\nEND\n"));
  struct play_order again;
  memset(&again, 0, sizeof again);
  assert(play_order_parse(text, &again) == 4 && again.phaseCount == 2 && again.skipCount == 1);
  for (int i = 0; i < 4; i++)
    assert(!strcmp(again.games[i].plain, po.games[i].plain) && again.games[i].phase == po.games[i].phase);
  free(text);
  play_order_free(&again);

  // A bare list (no header) is read whole; nothing in it is 0.
  assert(play_order_parse("# my list\nGlazed\nUnbound\n", &po) == 2 && !po.name[0] && po.phaseCount == 0 && po.games[0].phase == -1);
  assert(play_order_parse("ROPEAWAY PLAY ORDER\nNAME: x\nEND\n", &po) == 0);
  assert(play_order_parse("", &po) == 0 && play_order_parse(NULL, &po) == 0);

  // File names.
  char f[80];
  play_order_file_name("Story climb!", f, sizeof f), assert(!strcmp(f, "story-climb.txt"));
  play_order_file_name("  My  2nd order ", f, sizeof f), assert(!strcmp(f, "my-2nd-order.txt"));
  play_order_file_name("***", f, sizeof f), assert(!strcmp(f, "play-order.txt"));

  // The prompt: every answer, the games, the format.
  int answers[64];
  play_order_built_in_answers(answers);
  answers[2] = -1;
  struct po_listed games[] = {{"Glazed", "GBA", "romhack", "Emerald", "Tunod", "Complete", "Vanilla", "Mixed",
                               "New region, Long", "A new journey. It adds more.", },
                              {"Mystery Hack", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL}};
  char *prompt = play_order_prompt(answers, "No horror themes", games, 2);
  assert(prompt);
  assert(strstr(prompt, "- How the order builds up: Save the best for last\n"));
  assert(strstr(prompt, "- What matters most: no preference\n"));
  assert(strstr(prompt, "- Difficulty: Keep difficulty hacks out, for replays\n"));
  assert(strstr(prompt, "- Also: No horror themes\n"));
  assert(strstr(prompt, "7. You may add games I don't have"));
  assert(strstr(prompt, "- Glazed | GBA | romhack | Emerald | Tunod | Complete | Vanilla | Mixed | New region, Long | A new journey.\n"));
  assert(strstr(prompt, "- Mystery Hack |  |  |"));
  assert(strstr(prompt, "ROPEAWAY PLAY ORDER\nNAME: <"));
  free(prompt);
  answers[PO_QUESTION_COUNT - 1] = 0;
  prompt = play_order_prompt(answers, "", games, 1);
  assert(prompt && !strstr(prompt, "You may add games") && !strstr(prompt, "- Also:"));
  free(prompt);

  // The key route: the request's JSON and the answer's text.
  char *req = play_order_claude_request("Say \"hi\"\nnow\\");
  assert(req && strstr(req, "\"content\":\"Say \\\"hi\\\"\\nnow\\\\\"}]}") && strstr(req, "\"model\":\"" PO_CLAUDE_MODEL "\""));
  free(req);
  char err[200];
  char *got = play_order_claude_answer("{\"id\":\"m\",\"content\":[{\"type\":\"text\",\"text\":\"ROPEAWAY PLAY ORDER\\n1. "
                                       "Pok\\u00e9mon Glazed \\ud83d\\ude00\\n\"},{\"type\":\"text\",\"text\":\"2. Unbound\"}],"
                                       "\"stop_reason\":\"end_turn\"}",
                                       err, sizeof err);
  assert(got && !strcmp(got, "ROPEAWAY PLAY ORDER\n1. Pok\xc3\xa9mon Glazed \xf0\x9f\x98\x80\n2. Unbound"));
  free(got);
  assert(!play_order_claude_answer("{\"type\":\"error\",\"error\":{\"type\":\"authentication_error\",\"message\":\"invalid x-api-key\"}}",
                                   err, sizeof err));
  assert(!strcmp(err, "invalid x-api-key"));
  char key[200];
  assert(play_order_key_clean("  sk-ant-api03-abcdefghijklmnopqrstuvwxyz_0123\r\n", key, sizeof key));
  assert(!strcmp(key, "sk-ant-api03-abcdefghijklmnopqrstuvwxyz_0123"));
  assert(!play_order_key_clean("short", key, sizeof key) && !play_order_key_clean("has a \"quote\" in it 0123456789", key, sizeof key));

  play_order_free(&po);
  puts("play order: ok");
  return 0;
}
