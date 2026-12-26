// SAVE EDITOR for 3DS games (n3ds/Save3dsNative.kt): the desktop's editor of X / Y, Omega Ruby / Alpha Sapphire, Sun /
// Moon and Ultra Sun / Ultra Moon saves (linux/n3ds/save_edit_3ds.cpp) behind a handle. Every check, the block CRCs and
// the Sun-family signature are the desktop's own; this file only carries values across. A failed change comes back as
// its reason (a String), a done one as null.
#include <jni.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

#include "pk_contest_jni.h"
#include "pk_moves_jni.h"
#include "save_edit.h"

// The desktop sets these in save_edit.c, which isn't built here; save_edit_3ds.cpp fills them in.
const struct se_ops *se_gen6_ops = nullptr;
const struct se_ops *se_gen7_ops = nullptr;

namespace {

constexpr int kMonInts = 31;

save_edit *edit(jlong h) { return reinterpret_cast<save_edit *>(static_cast<intptr_t>(h)); }

jstring str(JNIEnv *env, const char *s) { return s ? env->NewStringUTF(s) : nullptr; }

jstring result(JNIEnv *env, bool ok, const char *why) { return ok ? nullptr : env->NewStringUTF(why[0] ? why : "refused"); }

jobjectArray names(JNIEnv *env, save_edit *e, int count, const char *(*name)(save_edit *, int)) {
  jclass cls = env->FindClass("java/lang/String");
  jobjectArray out = env->NewObjectArray(count, cls, nullptr);
  for (int i = 0; i < count; i++) {
    const char *n = name ? name(e, i) : nullptr;
    if (n && *n) {
      jstring s = env->NewStringUTF(n);
      env->SetObjectArrayElement(out, i, s);
      env->DeleteLocalRef(s);
    }
  }
  return out;
}

// VALUES (nMon's ints) into M; false when there aren't that many.
bool take(JNIEnv *env, jintArray values, se_mon &m) {
  if (env->GetArrayLength(values) != kMonInts) return false;
  jint v[kMonInts];
  env->GetIntArrayRegion(values, 0, kMonInts, v);
  int i = 0;
  m.species = v[i++], m.level = v[i++], m.nature = v[i++], m.held = v[i++], m.ability = v[i++];
  for (int k = 0; k < 4; k++) m.moves[k] = v[i++];
  for (int k = 0; k < 6; k++) m.ivs[k] = v[i++];
  for (int k = 0; k < 6; k++) m.evs[k] = v[i++];
  m.shiny = v[i++] != 0, m.egg = v[i++] != 0;
  i += 2;  // hp, maxHp
  for (int k = 0; k < SE_CONTEST; k++) m.contestStats[k] = v[i++];
  return true;
}

}  // namespace

#define FN(name) Java_com_pokedaisy_app_n3ds_Save3dsNative_##name

extern "C" {

JNIEXPORT jlong JNICALL FN(nOpen)(JNIEnv *env, jobject, jbyteArray save, jstring cart, jobjectArray why) {
  jsize n = env->GetArrayLength(save);
  jbyte *bytes = env->GetByteArrayElements(save, nullptr);
  const char *path = env->GetStringUTFChars(cart, nullptr);
  char err[512] = "";
  save_edit *e = se_open_gen6(reinterpret_cast<const uint8_t *>(bytes), static_cast<size_t>(n), path, err, sizeof err);
  env->ReleaseStringUTFChars(cart, path);
  env->ReleaseByteArrayElements(save, bytes, JNI_ABORT);
  if (!e && why && env->GetArrayLength(why) > 0) {
    jstring s = env->NewStringUTF(err[0] ? err : "This save can't be read");
    env->SetObjectArrayElement(why, 0, s);
  }
  return static_cast<jlong>(reinterpret_cast<intptr_t>(e));
}

JNIEXPORT void JNICALL FN(nClose)(JNIEnv *, jobject, jlong h) {
  if (save_edit *e = edit(h); e && e->ops) e->ops->free(e);
}

JNIEXPORT jstring JNICALL FN(nTitle)(JNIEnv *env, jobject, jlong h) { return str(env, edit(h)->ops->title(edit(h))); }
JNIEXPORT jint JNICALL FN(nGeneration)(JNIEnv *, jobject, jlong h) { return edit(h)->ops == se_gen7_ops ? 7 : 6; }

JNIEXPORT jlong JNICALL FN(nMoney)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->money(edit(h)); }
JNIEXPORT jlong JNICALL FN(nMoneyMax)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->money_max(edit(h)); }
JNIEXPORT jstring JNICALL FN(nSetMoney)(JNIEnv *env, jobject, jlong h, jlong v) {
  char why[256] = "";
  return result(env, edit(h)->ops->set_money(edit(h), static_cast<long>(v), why, sizeof why), why);
}

JNIEXPORT jint JNICALL FN(nPockets)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->pockets(edit(h)); }
JNIEXPORT jstring JNICALL FN(nPocketName)(JNIEnv *env, jobject, jlong h, jint p) {
  return str(env, edit(h)->ops->pocket_name(edit(h), p));
}
JNIEXPORT jint JNICALL FN(nPocketSlots)(JNIEnv *, jobject, jlong h, jint p) {
  return edit(h)->ops->pocket_slots(edit(h), p);
}
JNIEXPORT jstring JNICALL FN(nPocketLocked)(JNIEnv *env, jobject, jlong h, jint p) {
  return str(env, edit(h)->ops->pocket_locked(edit(h), p));
}
// The pocket's stacks as id, count pairs (an empty slot is 0, 0).
JNIEXPORT jintArray JNICALL FN(nPocketItems)(JNIEnv *env, jobject, jlong h, jint p) {
  save_edit *e = edit(h);
  int slots = e->ops->pocket_slots(e, p);
  jintArray out = env->NewIntArray(slots * 2);
  jint *v = env->GetIntArrayElements(out, nullptr);
  for (int s = 0; s < slots; s++) {
    se_item it{};
    if (!e->ops->pocket_item(e, p, s, &it)) it = {};
    v[s * 2] = it.id;
    v[s * 2 + 1] = it.count;
  }
  env->ReleaseIntArrayElements(out, v, 0);
  return out;
}
JNIEXPORT jstring JNICALL FN(nSetItem)(JNIEnv *env, jobject, jlong h, jint p, jint s, jint id, jint count) {
  char why[256] = "";
  return result(env, edit(h)->ops->set_item(edit(h), p, s, id, count, why, sizeof why), why);
}
JNIEXPORT jint JNICALL FN(nItemMaxCount)(JNIEnv *, jobject, jlong h, jint p, jint id) {
  return edit(h)->ops->item_max_count(edit(h), p, id);
}
JNIEXPORT jint JNICALL FN(nItemPocket)(JNIEnv *, jobject, jlong h, jint id) {
  save_edit *e = edit(h);
  return e->ops->item_pocket ? e->ops->item_pocket(e, id) : -1;
}

JNIEXPORT jint JNICALL FN(nBoxes)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->boxes(edit(h)); }
JNIEXPORT jint JNICALL FN(nBoxSlots)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->box_slots(edit(h)); }

// A Pokemon as kMonInts ints: species, level, nature, held, ability, moves[4], ivs[6], evs[6], shiny, egg, hp, maxHp,
// contestStats[6]; null for an empty slot. Its nickname comes from nMonName.
JNIEXPORT jintArray JNICALL FN(nMon)(JNIEnv *env, jobject, jlong h, jint box, jint slot) {
  se_mon m{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &m)) return nullptr;
  jint v[kMonInts];
  int i = 0;
  v[i++] = m.species, v[i++] = m.level, v[i++] = m.nature, v[i++] = m.held, v[i++] = m.ability;
  for (int k = 0; k < 4; k++) v[i++] = m.moves[k];
  for (int k = 0; k < 6; k++) v[i++] = m.ivs[k];
  for (int k = 0; k < 6; k++) v[i++] = m.evs[k];
  v[i++] = m.shiny, v[i++] = m.egg, v[i++] = m.hp, v[i++] = m.maxHp;
  for (int k = 0; k < SE_CONTEST; k++) v[i++] = m.contestStats[k];
  jintArray out = env->NewIntArray(kMonInts);
  env->SetIntArrayRegion(out, 0, kMonInts, v);
  return out;
}
JNIEXPORT jstring JNICALL FN(nMonName)(JNIEnv *env, jobject, jlong h, jint box, jint slot) {
  se_mon m{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &m)) return nullptr;
  return env->NewStringUTF(m.nick);
}
// The MOVES page's lists, facts and refusals (pk_moves_jni.h).
JNIEXPORT jintArray JNICALL FN(nLearnList)(JNIEnv *env, jobject, jlong h, jint species, jint level) {
  return pk_moves::learnList(env, edit(h), species, level);
}
JNIEXPORT jstring JNICALL FN(nMoveInfo)(JNIEnv *env, jobject, jlong h, jint move) {
  return pk_moves::moveInfo(env, edit(h), move);
}
JNIEXPORT jobjectArray JNICALL FN(nMoveProblems)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon now{}, want{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &now)) return nullptr;
  want = now;
  return take(env, values, want) ? pk_moves::problems(env, edit(h), now, want) : nullptr;
}
JNIEXPORT jintArray JNICALL FN(nKeepRest)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon now{}, want{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &now)) return nullptr;
  want = now;
  return take(env, values, want) ? pk_moves::keepRest(env, edit(h), now, want) : nullptr;
}
// The slot's Pokemon changed to V (nMon's ints). The fields nMon doesn't carry stay as they are.
// CONTEST STATS' READY TO EVOLVE (pk_contest_jni.h); null when the slot is empty.
JNIEXPORT jintArray JNICALL FN(nContest)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon want{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &want) || !take(env, values, want)) return nullptr;
  return pk_contest::state(env, edit(h), want);
}
JNIEXPORT jstring JNICALL FN(nSetMon)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  save_edit *e = edit(h);
  se_mon m{};
  if (!e->ops->mon(e, box, slot, &m)) return env->NewStringUTF("That slot is empty");
  if (!take(env, values, m)) return env->NewStringUTF("refused");
  char why[320] = "";
  return result(env, e->ops->set_mon(e, box, slot, &m, why, sizeof why), why);
}
JNIEXPORT jint JNICALL FN(nHeal)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->heal(edit(h)); }

JNIEXPORT jobjectArray JNICALL FN(nSpeciesNames)(JNIEnv *env, jobject, jlong h) {
  save_edit *e = edit(h);
  return names(env, e, e->ops->species_max(e) + 1, e->ops->species_name);
}
JNIEXPORT jobjectArray JNICALL FN(nMoveNames)(JNIEnv *env, jobject, jlong h) {
  save_edit *e = edit(h);
  return names(env, e, e->ops->move_max(e) + 1, e->ops->move_name);
}
JNIEXPORT jobjectArray JNICALL FN(nItemNames)(JNIEnv *env, jobject, jlong h) {
  save_edit *e = edit(h);
  return names(env, e, e->ops->item_max(e) + 1, e->ops->item_name);
}
// SPECIES' abilities: { first, second } (second null when it has one).
JNIEXPORT jobjectArray JNICALL FN(nAbilities)(JNIEnv *env, jobject, jlong h, jint species) {
  const char *a = nullptr, *b = nullptr;
  jobjectArray out = env->NewObjectArray(2, env->FindClass("java/lang/String"), nullptr);
  if (edit(h)->ops->abilities(edit(h), species, &a, &b)) {
    if (a) env->SetObjectArrayElement(out, 0, env->NewStringUTF(a));
    if (b) env->SetObjectArrayElement(out, 1, env->NewStringUTF(b));
  }
  return out;
}

// The changed save, whole; null with the reason in WHY[0].
JNIEXPORT jbyteArray JNICALL FN(nBuild)(JNIEnv *env, jobject, jlong h, jobjectArray why) {
  uint8_t *out = nullptr;
  size_t size = 0;
  char err[256] = "";
  if (!edit(h)->ops->build(edit(h), &out, &size, err, sizeof err)) {
    if (why && env->GetArrayLength(why) > 0) env->SetObjectArrayElement(why, 0, env->NewStringUTF(err[0] ? err : "refused"));
    free(out);
    return nullptr;
  }
  jbyteArray a = env->NewByteArray(static_cast<jsize>(size));
  env->SetByteArrayRegion(a, 0, static_cast<jsize>(size), reinterpret_cast<const jbyte *>(out));
  free(out);
  return a;
}
// The file as read back: null when it's the save as built, else why not.
JNIEXPORT jstring JNICALL FN(nVerify)(JNIEnv *env, jobject, jlong h, jbyteArray bytes) {
  jsize n = env->GetArrayLength(bytes);
  jbyte *b = env->GetByteArrayElements(bytes, nullptr);
  char why[256] = "";
  bool ok = edit(h)->ops->verify(edit(h), reinterpret_cast<const uint8_t *>(b), static_cast<size_t>(n), why, sizeof why);
  env->ReleaseByteArrayElements(bytes, b, JNI_ABORT);
  return result(env, ok, why);
}

}  // extern "C"
