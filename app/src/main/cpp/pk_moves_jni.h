// EDIT SAVE's MOVES page for both save bridges (pk_saveedit_jni.cpp, pk_save3ds_jni.cpp; saveedit/MovePicks.kt reads
// these): linux/move_picks.c's lists and problems as arrays. The desktop's own rules; nothing is decided here.
#pragma once
#include <jni.h>

#include <cstdio>

#include "move_picks.h"

namespace pk_moves {

// What SPECIES learns: the lists the game's can't tell (SE_MISS_*), then move, how (SE_HOW_*), level, number for each,
// the ones it can have by LEVEL first. Null when there's no list.
inline jintArray learnList(JNIEnv *env, save_edit *e, int species, int level) {
  static thread_local se_learn list[MP_CAP];
  static thread_local jint v[1 + 4 * MP_CAP];
  unsigned missing = 0;
  int n = mp_list(e, species, level, list, MP_CAP, &missing);
  if (n <= 0) return nullptr;
  v[0] = static_cast<jint>(missing);
  for (int i = 0; i < n; i++) {
    jint *at = v + 1 + 4 * i;
    at[0] = list[i].move, at[1] = list[i].how, at[2] = list[i].level, at[3] = list[i].number;
  }
  jintArray out = env->NewIntArray(1 + 4 * n);
  env->SetIntArrayRegion(out, 0, 1 + 4 * n, v);
  return out;
}

// MOVE's "power|PP|type", null when the game's table isn't known.
inline jstring moveInfo(JNIEnv *env, save_edit *e, int move) {
  const char *type = nullptr;
  int power = 0, pp = 0;
  if (move <= 0 || !e->ops->move_info || !e->ops->move_info(e, move, &type, &power, &pp)) return nullptr;
  char text[96];
  snprintf(text, sizeof text, "%d|%d|%s", power, pp, type ? type : "");
  return env->NewStringUTF(text);
}

// The moves of WANT the game won't take, over the ones NOW knows: "slot|why|level|name" each.
inline jobjectArray problems(JNIEnv *env, save_edit *e, const se_mon &now, const se_mon &want) {
  mp_problem p[4];
  int n = mp_problems(e, &now, &want, p);
  jobjectArray out = env->NewObjectArray(n, env->FindClass("java/lang/String"), nullptr);
  for (int i = 0; i < n; i++) {
    char text[96];
    snprintf(text, sizeof text, "%d|%d|%d|%s", p[i].slot, p[i].why, p[i].level, p[i].name);
    env->SetObjectArrayElement(out, i, env->NewStringUTF(text));
  }
  return out;
}

// KEEP THE REST: WANT's four moves, then their PP Ups, without its problems.
inline jintArray keepRest(JNIEnv *env, save_edit *e, const se_mon &now, se_mon want) {
  mp_problem p[4];
  mp_keep_rest(&now, &want, p, mp_problems(e, &now, &want, p));
  jint v[8];
  for (int i = 0; i < 4; i++) v[i] = want.moves[i], v[4 + i] = want.ppUps[i];
  jintArray out = env->NewIntArray(8);
  env->SetIntArrayRegion(out, 0, 8, v);
  return out;
}

}  // namespace pk_moves
