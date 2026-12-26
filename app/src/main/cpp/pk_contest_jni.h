// EDIT SAVE's CONTEST STATS page for both save bridges (pk_saveedit_jni.cpp, pk_save3ds_jni.cpp; saveedit/ContestPage.kt
// reads it): linux/contest.c's answer. The desktop's own rules; nothing is decided here.
#pragma once
#include <jni.h>

#include "contest.h"

namespace pk_contest {

// How near the slot's Pokemon, as WANT has it, is to evolving by its beauty: {CT_*, the BEAUTY it needs}.
inline jintArray state(JNIEnv *env, save_edit *e, const se_mon &want) {
  int need = 0;
  const jint v[2] = {ct_state(e, &want, &need), need};
  jintArray out = env->NewIntArray(2);
  env->SetIntArrayRegion(out, 0, 2, v);
  return out;
}

}  // namespace pk_contest
