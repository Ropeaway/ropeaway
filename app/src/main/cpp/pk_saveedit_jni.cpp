// EDIT SAVE (SaveEdit.kt): the desktop's save editor (linux/save_edit.c for the GBA games and the hacks that keep their
// layout, linux/dsperate/save_edit_ds.cpp for Platinum, Diamond / Pearl, HeartGold / SoulSilver, Black / White and
// Black 2 / White 2) behind a handle, built as it is on Windows and Linux so both apps edit a save the same way. Every
// check, checksum and table is the desktop's own; this file only carries values across. A refused change comes back as
// its reason (a String), a done one as null. Nothing is written here: the app writes what nBuild gives it, with its own
// backup and read-back.
#include <jni.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <mutex>

extern "C" {
#include "http.h"  // no C++ guard of its own
}
#include "legality.h"
#include "pk_contest_jni.h"
#include "pk_moves_jni.h"
#include "presets.h"
#include "save_edit.h"
#include "stat_tools.h"

namespace {

// A Pokemon as kMonInts ints: species, level, nature, held, ability, moves[4], ivs[6], evs[6], shiny, egg, hp, maxHp
// (the 3DS bridge's 25, pk_save3ds_jni.cpp), then extras, friendship, ppUps[4], exp, origin, tid, metGame, metLevel,
// noIvs, ball, contest, contestStats[6]. Its nickname and OT name come from nMonText.
constexpr int kMonInts = 45;

save_edit *edit(jlong h) { return reinterpret_cast<save_edit *>(static_cast<intptr_t>(h)); }

jstring str(JNIEnv *env, const char *s) { return s ? env->NewStringUTF(s) : nullptr; }

jstring result(JNIEnv *env, bool ok, const char *why) { return ok ? nullptr : env->NewStringUTF(why[0] ? why : "refused"); }

void tell(JNIEnv *env, jobjectArray why, const char *text) {
  if (!why || env->GetArrayLength(why) < 1) return;
  jstring s = env->NewStringUTF(text);
  env->SetObjectArrayElement(why, 0, s);
  env->DeleteLocalRef(s);
}

jobjectArray names(JNIEnv *env, save_edit *e, int count, const char *(*name)(save_edit *, int)) {
  jclass cls = env->FindClass("java/lang/String");
  jobjectArray out = env->NewObjectArray(count > 0 ? count : 0, cls, nullptr);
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

jintArray ints(JNIEnv *env, const int *v, int n) {
  jintArray out = env->NewIntArray(n > 0 ? n : 0);
  if (n > 0) env->SetIntArrayRegion(out, 0, n, reinterpret_cast<const jint *>(v));
  return out;
}

jintArray shorts(JNIEnv *env, const uint16_t *v, int n) {
  jintArray out = env->NewIntArray(n > 0 ? n : 0);
  if (n <= 0) return out;
  jint *w = env->GetIntArrayElements(out, nullptr);
  for (int i = 0; i < n; i++) w[i] = v[i];
  env->ReleaseIntArrayElements(out, w, 0);
  return out;
}

void put(const se_mon &m, jint *v) {
  int i = 0;
  v[i++] = m.species, v[i++] = m.level, v[i++] = m.nature, v[i++] = m.held, v[i++] = m.ability;
  for (int k = 0; k < 4; k++) v[i++] = m.moves[k];
  for (int k = 0; k < 6; k++) v[i++] = m.ivs[k];
  for (int k = 0; k < 6; k++) v[i++] = m.evs[k];
  v[i++] = m.shiny, v[i++] = m.egg, v[i++] = m.hp, v[i++] = m.maxHp;
  v[i++] = m.extras, v[i++] = m.friendship;
  for (int k = 0; k < 4; k++) v[i++] = m.ppUps[k];
  v[i++] = static_cast<jint>(m.exp), v[i++] = m.origin, v[i++] = static_cast<jint>(static_cast<uint32_t>(m.tid));
  v[i++] = m.metGame, v[i++] = m.metLevel, v[i++] = m.noIvs, v[i++] = m.ball;
  v[i++] = m.contest;
  for (int k = 0; k < SE_CONTEST; k++) v[i++] = m.contestStats[k];
}

// The fields the editor changes, from V; the read-only ones (hp, maxHp, extras, origin and where it came from, noIvs, contest)
// stay as the save has them.
void take(const jint *v, se_mon &m) {
  int i = 0;
  m.species = v[i++], m.level = v[i++], m.nature = v[i++], m.held = v[i++], m.ability = v[i++];
  for (int k = 0; k < 4; k++) m.moves[k] = v[i++];
  for (int k = 0; k < 6; k++) m.ivs[k] = v[i++];
  for (int k = 0; k < 6; k++) m.evs[k] = v[i++];
  m.shiny = v[i++] != 0, m.egg = v[i++] != 0;
  i += 3;  // hp, maxHp, extras
  m.friendship = v[i++];
  for (int k = 0; k < 4; k++) m.ppUps[k] = v[i++];
  m.exp = v[i++];
  i += 5;  // origin, tid, metGame, metLevel, noIvs
  m.ball = v[i++];
  i += 1;  // contest
  for (int k = 0; k < SE_CONTEST; k++) m.contestStats[k] = v[i++];
}

// A Pokemon being changed: the slot's (for what the editor never changes: HP, where it came from) with V and NICK
// over it. False when the slot is empty or V isn't a Pokemon's ints.
bool draft(JNIEnv *env, save_edit *e, jint box, jint slot, jintArray values, jstring nick, se_mon &m) {
  m = se_mon{};
  if (!e->ops->mon(e, box, slot, &m) || env->GetArrayLength(values) != kMonInts) return false;
  jint v[kMonInts];
  env->GetIntArrayRegion(values, 0, kMonInts, v);
  take(v, m);
  if (nick) {
    const char *n = env->GetStringUTFChars(nick, nullptr);
    snprintf(m.nick, sizeof m.nick, "%s", n);
    env->ReleaseStringUTFChars(nick, n);
  }
  return true;
}

jobjectArray objects(JNIEnv *env, int n) { return env->NewObjectArray(n, env->FindClass("java/lang/Object"), nullptr); }

// M as the app reads a Pokemon back: {its ints, its nickname}.
jobjectArray monOut(JNIEnv *env, const se_mon &m) {
  jobjectArray out = objects(env, 2);
  jint w[kMonInts];
  put(m, w);
  env->SetObjectArrayElement(out, 0, ints(env, reinterpret_cast<const int *>(w), kMonInts));
  env->SetObjectArrayElement(out, 1, env->NewStringUTF(m.nick));
  return out;
}

jobjectArray strings(JNIEnv *env, const char *const *v, int n) {
  jobjectArray out = env->NewObjectArray(n > 0 ? n : 0, env->FindClass("java/lang/String"), nullptr);
  for (int i = 0; i < n; i++) {
    jstring s = env->NewStringUTF(v[i] ? v[i] : "");
    env->SetObjectArrayElement(out, i, s);
    env->DeleteLocalRef(s);
  }
  return out;
}

bool six(JNIEnv *env, jintArray a, int out[6]) {
  if (!a || env->GetArrayLength(a) != 6) return false;
  env->GetIntArrayRegion(a, 0, 6, reinterpret_cast<jint *>(out));
  return true;
}

JavaVM *gVm;

// PRESETS: the sets read from the app's presets folder (nPresetsLoad), and the last PASTE SET's. One lock for both:
// they're read off the UI thread.
std::mutex gSetsLock;
preset_list gSets, gPaste;

}  // namespace

// The desktop's presets.c downloads GET SETS through http.h; here that's the app's own HTTPS (SaveEditNative.httpGet),
// so both apps fetch the same files the same way.
extern "C" char *http_get(const char *url, const char *header, size_t max, size_t *size) {
  (void)header;
  JNIEnv *env = nullptr;
  if (!gVm || gVm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK || !env) return nullptr;
  jclass cls = env->FindClass("com/pokedaisy/app/saveedit/SaveEditNative");
  jmethodID get = cls ? env->GetStaticMethodID(cls, "httpGet", "(Ljava/lang/String;I)[B") : nullptr;
  if (!get) {
    env->ExceptionClear();
    return nullptr;
  }
  jstring u = env->NewStringUTF(url);
  auto body = static_cast<jbyteArray>(env->CallStaticObjectMethod(cls, get, u, static_cast<jint>(max)));
  env->DeleteLocalRef(u);
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    return nullptr;
  }
  if (!body) return nullptr;
  jsize n = env->GetArrayLength(body);
  char *out = static_cast<size_t>(n) <= max ? static_cast<char *>(malloc(static_cast<size_t>(n) + 1)) : nullptr;
  if (out) {
    env->GetByteArrayRegion(body, 0, n, reinterpret_cast<jbyte *>(out));
    out[n] = 0;
    if (size) *size = static_cast<size_t>(n);
  }
  env->DeleteLocalRef(body);
  return out;
}

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM *vm, void *) {
  gVm = vm;
  return JNI_VERSION_1_6;
}

namespace {

}  // namespace

#define FN(name) Java_com_pokedaisy_app_saveedit_SaveEditNative_##name

extern "C" {

// SAVE for the game in ROM (a .gba, or a .nds: its header and tables decide the layout); 0 with why in WHY[0].
JNIEXPORT jlong JNICALL FN(nOpen)(JNIEnv *env, jobject, jstring save, jstring rom, jobjectArray why) {
  se_gen4_opener = se_open_gen4;  // the desktop's main.c sets this at start: the DS games' part
  const char *s = env->GetStringUTFChars(save, nullptr);
  const char *r = env->GetStringUTFChars(rom, nullptr);
  char err[512] = "";
  save_edit *e = se_open(s, r, err, sizeof err);
  env->ReleaseStringUTFChars(save, s);
  env->ReleaseStringUTFChars(rom, r);
  if (!e) tell(env, why, err[0] ? err : "This save can't be read");
  return static_cast<jlong>(reinterpret_cast<intptr_t>(e));
}

JNIEXPORT void JNICALL FN(nClose)(JNIEnv *, jobject, jlong h) { se_close(edit(h)); }

JNIEXPORT jstring JNICALL FN(nTitle)(JNIEnv *env, jobject, jlong h) { return str(env, edit(h)->ops->title(edit(h))); }
JNIEXPORT jint JNICALL FN(nGeneration)(JNIEnv *, jobject, jlong h) { return se_generation(edit(h)); }

JNIEXPORT jlong JNICALL FN(nMoney)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->money(edit(h)); }
JNIEXPORT jlong JNICALL FN(nMoneyMax)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->money_max(edit(h)); }
JNIEXPORT jstring JNICALL FN(nSetMoney)(JNIEnv *env, jobject, jlong h, jlong v) {
  char why[256] = "";
  return result(env, edit(h)->ops->set_money(edit(h), static_cast<long>(v), why, sizeof why), why);
}
JNIEXPORT jlong JNICALL FN(nCoins)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->coins(edit(h)); }
JNIEXPORT jstring JNICALL FN(nSetCoins)(JNIEnv *env, jobject, jlong h, jlong v) {
  char why[256] = "";
  return result(env, edit(h)->ops->set_coins(edit(h), static_cast<long>(v), why, sizeof why), why);
}

JNIEXPORT jint JNICALL FN(nPockets)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->pockets(edit(h)); }
JNIEXPORT jstring JNICALL FN(nPocketName)(JNIEnv *env, jobject, jlong h, jint p) {
  return str(env, edit(h)->ops->pocket_name(edit(h), p));
}
JNIEXPORT jint JNICALL FN(nPocketSlots)(JNIEnv *, jobject, jlong h, jint p) { return edit(h)->ops->pocket_slots(edit(h), p); }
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
// The pocket ID goes in, -1 when not known; -2 when the game can't tell (ADD ANY ITEM then lists every item).
JNIEXPORT jint JNICALL FN(nItemPocket)(JNIEnv *, jobject, jlong h, jint id) {
  save_edit *e = edit(h);
  return e->ops->item_pocket ? e->ops->item_pocket(e, id) : -2;
}

JNIEXPORT jint JNICALL FN(nBoxes)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->boxes(edit(h)); }
JNIEXPORT jint JNICALL FN(nBoxSlots)(JNIEnv *, jobject, jlong h) { return edit(h)->ops->box_slots(edit(h)); }

JNIEXPORT jintArray JNICALL FN(nMon)(JNIEnv *env, jobject, jlong h, jint box, jint slot) {
  se_mon m{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &m)) return nullptr;
  jint v[kMonInts];
  put(m, v);
  jintArray out = env->NewIntArray(kMonInts);
  env->SetIntArrayRegion(out, 0, kMonInts, v);
  return out;
}
// { nickname, OT name } (the OT empty where the game's origin isn't read).
JNIEXPORT jobjectArray JNICALL FN(nMonText)(JNIEnv *env, jobject, jlong h, jint box, jint slot) {
  se_mon m{};
  if (!edit(h)->ops->mon(edit(h), box, slot, &m)) return nullptr;
  jobjectArray out = env->NewObjectArray(2, env->FindClass("java/lang/String"), nullptr);
  env->SetObjectArrayElement(out, 0, env->NewStringUTF(m.nick));
  env->SetObjectArrayElement(out, 1, env->NewStringUTF(m.origin ? m.ot : ""));
  return out;
}
// The slot's Pokemon changed to V (nMon's ints) named NICK. The fields nMon reads but the editor doesn't change stay
// as they are.
JNIEXPORT jstring JNICALL FN(nSetMon)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values, jstring nick) {
  save_edit *e = edit(h);
  se_mon m{};
  if (!e->ops->mon(e, box, slot, &m)) return env->NewStringUTF("That slot is empty");
  if (env->GetArrayLength(values) != kMonInts) return env->NewStringUTF("refused");
  jint v[kMonInts];
  env->GetIntArrayRegion(values, 0, kMonInts, v);
  take(v, m);
  if (nick) {
    const char *n = env->GetStringUTFChars(nick, nullptr);
    snprintf(m.nick, sizeof m.nick, "%s", n);
    env->ReleaseStringUTFChars(nick, n);
  }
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
JNIEXPORT jobjectArray JNICALL FN(nNatureNames)(JNIEnv *env, jobject) {
  jobjectArray out = env->NewObjectArray(25, env->FindClass("java/lang/String"), nullptr);
  for (int i = 0; i < 25; i++) env->SetObjectArrayElement(out, i, env->NewStringUTF(se_nature_name(i)));
  return out;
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
// The moves SPECIES may know at LEVEL, then 1 when the list is complete (a retail game: set_mon refuses others) or 0;
// null when the game's lists aren't known.
JNIEXPORT jintArray JNICALL FN(nLearnable)(JNIEnv *env, jobject, jlong h, jint species, jint level) {
  save_edit *e = edit(h);
  if (!e->ops->learnable) return nullptr;
  uint16_t moves[1024];
  bool complete = false;
  int n = e->ops->learnable(e, species, level, moves, 1023, &complete);
  if (n < 0) return nullptr;
  moves[n] = complete ? 1 : 0;
  return shorts(env, moves, n + 1);
}
// The MOVES page's lists, facts and refusals (pk_moves_jni.h).
JNIEXPORT jintArray JNICALL FN(nLearnList)(JNIEnv *env, jobject, jlong h, jint species, jint level) {
  return pk_moves::learnList(env, edit(h), species, level);
}
JNIEXPORT jstring JNICALL FN(nMoveInfo)(JNIEnv *env, jobject, jlong h, jint move) {
  return pk_moves::moveInfo(env, edit(h), move);
}
JNIEXPORT jobjectArray JNICALL FN(nMoveProblems)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon now{}, want;
  if (!edit(h)->ops->mon(edit(h), box, slot, &now) || !draft(env, edit(h), box, slot, values, nullptr, want)) return nullptr;
  return pk_moves::problems(env, edit(h), now, want);
}
JNIEXPORT jintArray JNICALL FN(nKeepRest)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon now{}, want;
  if (!edit(h)->ops->mon(edit(h), box, slot, &now) || !draft(env, edit(h), box, slot, values, nullptr, want)) return nullptr;
  return pk_moves::keepRest(env, edit(h), now, want);
}
// CONTEST STATS' READY TO EVOLVE (pk_contest_jni.h); null when the slot is empty.
JNIEXPORT jintArray JNICALL FN(nContest)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  se_mon want;
  return draft(env, edit(h), box, slot, values, nullptr, want) ? pk_contest::state(env, edit(h), want) : nullptr;
}
// SPECIES' base stats (se_mon's order), null when the game's table isn't known.
JNIEXPORT jintArray JNICALL FN(nBaseStats)(JNIEnv *env, jobject, jlong h, jint species) {
  save_edit *e = edit(h);
  int s[6];
  if (!e->ops->base_stats || !e->ops->base_stats(e, species, s)) return nullptr;
  return ints(env, s, 6);
}
JNIEXPORT jint JNICALL FN(nNational)(JNIEnv *, jobject, jlong h, jint species) { return se_national(edit(h), species); }
JNIEXPORT jstring JNICALL FN(nGameName)(JNIEnv *env, jobject, jint game) { return str(env, se_game_name(game)); }

// MOVE and COPY IT (Gen 3).
JNIEXPORT jboolean JNICALL FN(nMoveReady)(JNIEnv *, jobject, jlong h) { return se_move_ready(edit(h)); }
JNIEXPORT jint JNICALL FN(nSlot)(JNIEnv *, jobject, jlong h, jint box, jint slot) { return se_slot(edit(h), box, slot); }
JNIEXPORT jint JNICALL FN(nPartyCount)(JNIEnv *, jobject, jlong h) { return se_party_count(edit(h)); }
JNIEXPORT jstring JNICALL FN(nMove)(JNIEnv *env, jobject, jlong h, jint fb, jint fs, jint tb, jint ts) {
  char why[256] = "";
  return result(env, se_move(edit(h), fb, fs, tb, ts, why, sizeof why), why);
}
JNIEXPORT jstring JNICALL FN(nCopy)(JNIEnv *env, jobject, jlong h, jint fb, jint fs, jint tb, jint ts) {
  char why[256] = "";
  return result(env, se_copy(edit(h), fb, fs, tb, ts, why, sizeof why), why);
}

// MAKE AN EGG and MAKE THE OTHER STARTERS (Gen 3, the retail games' tables).
JNIEXPORT jboolean JNICALL FN(nTablesReady)(JNIEnv *, jobject, jlong h) { return se_tables_ready(edit(h)); }
JNIEXPORT jintArray JNICALL FN(nEggSpecies)(JNIEnv *env, jobject, jlong h) {
  int out[1024];
  return ints(env, out, se_egg_species(edit(h), out, 1024));
}
JNIEXPORT jintArray JNICALL FN(nFinalEvolutions)(JNIEnv *env, jobject, jlong h, jint species) {
  int out[32];
  return ints(env, out, se_final_evolutions(edit(h), species, out, 32));
}
JNIEXPORT jboolean JNICALL FN(nSameLine)(JNIEnv *, jobject, jlong h, jint a, jint b) { return se_same_line(edit(h), a, b); }
JNIEXPORT jboolean JNICALL FN(nMixedMoves)(JNIEnv *, jobject, jlong h, jint species) {
  return se_mixed_moves(edit(h), species);
}
// SPECIES' egg moves then its level-up moves, then how many of them are egg moves.
JNIEXPORT jintArray JNICALL FN(nEggMoves)(JNIEnv *env, jobject, jlong h, jint species) {
  uint16_t out[513];
  int eggs = 0;
  int n = se_egg_moves(edit(h), species, out, 512, &eggs);
  if (n < 0) n = 0;
  out[n] = static_cast<uint16_t>(eggs);
  return shorts(env, out, n + 1);
}
JNIEXPORT jintArray JNICALL FN(nEggDefaultMoves)(JNIEnv *env, jobject, jlong h, jint species) {
  int out[4] = {0, 0, 0, 0};
  return ints(env, out, se_egg_default_moves(edit(h), species, out));
}
// V: species, nature, ivs[6], moves[4], shiny.
JNIEXPORT jstring JNICALL FN(nMakeEgg)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values) {
  if (env->GetArrayLength(values) != 13) return env->NewStringUTF("refused");
  jint v[13];
  env->GetIntArrayRegion(values, 0, 13, v);
  se_egg egg{};
  egg.species = v[0], egg.nature = v[1];
  for (int k = 0; k < 6; k++) egg.ivs[k] = v[2 + k];
  for (int k = 0; k < 4; k++) egg.moves[k] = v[8 + k];
  egg.shiny = v[12] != 0;
  char why[256] = "";
  return result(env, se_make_egg(edit(h), box, slot, &egg, why, sizeof why), why);
}
JNIEXPORT jintArray JNICALL FN(nStarterOthers)(JNIEnv *env, jobject, jlong h, jint species) {
  int out[2] = {0, 0};
  return ints(env, out, se_starter_others(edit(h), species, out));
}
// Made from BOX / SLOT with NATURES: { box0, slot0, box1, slot1 } where they went, or null with why in WHY[0].
JNIEXPORT jintArray JNICALL FN(nMakeStarters)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray natures,
                                              jobjectArray why) {
  int nat[2] = {0, 0}, toBox[2] = {0, 0}, toSlot[2] = {0, 0};
  if (env->GetArrayLength(natures) == 2) env->GetIntArrayRegion(natures, 0, 2, reinterpret_cast<jint *>(nat));
  char err[256] = "";
  if (!se_make_starters(edit(h), box, slot, nat, toBox, toSlot, err, sizeof err)) {
    tell(env, why, err[0] ? err : "refused");
    return nullptr;
  }
  int out[4] = {toBox[0], toSlot[0], toBox[1], toSlot[1]};
  return ints(env, out, 4);
}

// TRAINER (Gen 3).
// { hours, minutes, seconds }, null when not known.
JNIEXPORT jintArray JNICALL FN(nPlayTime)(JNIEnv *env, jobject, jlong h) {
  int t[3] = {0, 0, 0};
  if (!se_play_time(edit(h), &t[0], &t[1], &t[2])) return nullptr;
  return ints(env, t, 3);
}
JNIEXPORT jboolean JNICALL FN(nSetPlayTime)(JNIEnv *, jobject, jlong h, jint hh, jint mm, jint ss) {
  return se_set_play_time(edit(h), hh, mm, ss);
}
JNIEXPORT jint JNICALL FN(nBadges)(JNIEnv *, jobject, jlong h) { return se_badges(edit(h)); }
JNIEXPORT jboolean JNICALL FN(nSetBadges)(JNIEnv *, jobject, jlong h, jint mask) { return se_set_badges(edit(h), mask); }
JNIEXPORT jint JNICALL FN(nHallOfFame)(JNIEnv *, jobject, jlong h) { return se_hall_of_fame(edit(h)); }
JNIEXPORT jstring JNICALL FN(nTrainerName)(JNIEnv *env, jobject, jlong h) {
  char name[64] = "";
  return se_trainer_name(edit(h), name, sizeof name) ? env->NewStringUTF(name) : nullptr;
}
JNIEXPORT jint JNICALL FN(nDexCount)(JNIEnv *, jobject, jlong h, jboolean caught) { return se_dex_count(edit(h), caught); }
JNIEXPORT jboolean JNICALL FN(nDexNational)(JNIEnv *, jobject, jlong h) { return se_dex_national(edit(h)); }
JNIEXPORT jint JNICALL FN(nDexFill)(JNIEnv *, jobject, jlong h, jboolean national) { return se_dex_fill(edit(h), national); }

// The changed save, whole; null with the reason in WHY[0].
JNIEXPORT jbyteArray JNICALL FN(nBuild)(JNIEnv *env, jobject, jlong h, jobjectArray why) {
  uint8_t *out = nullptr;
  size_t size = 0;
  char err[256] = "";
  if (!edit(h)->ops->build(edit(h), &out, &size, err, sizeof err)) {
    tell(env, why, err[0] ? err : "refused");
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

// The balls a Pokemon in this game can be in, in the order to offer them (empty: its ball isn't changed here).
JNIEXPORT jintArray JNICALL FN(nBalls)(JNIEnv *env, jobject, jlong h) {
  int list[32];
  int k = se_balls(edit(h), list, 32);
  jintArray out = env->NewIntArray(k);
  env->SetIntArrayRegion(out, 0, k, list);
  return out;
}

// A ball's name by its number.
JNIEXPORT jstring JNICALL FN(nBallName)(JNIEnv *env, jobject, jint ball) { return str(env, se_ball_name(ball)); }

// ---- LEGALITY (legality.h): a Pokemon being changed, as the desktop's LEGALITY row checks it ----

// {String[] what's wrong, int[] (1 hard | 2 fixable) each}; null when the slot is empty.
JNIEXPORT jobjectArray JNICALL FN(nLegality)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values,
                                            jstring nick) {
  save_edit *e = edit(h);
  se_mon m;
  if (!draft(env, e, box, slot, values, nick, m)) return nullptr;
  lg_issue v[LG_MAX];
  int n = lg_check(e, &m, v, LG_MAX), flags[LG_MAX];
  const char *text[LG_MAX];
  for (int i = 0; i < n; i++) text[i] = v[i].text, flags[i] = (v[i].hard ? 1 : 0) | (v[i].fixable ? 2 : 0);
  jobjectArray out = objects(env, 2);
  env->SetObjectArrayElement(out, 0, strings(env, text, n));
  env->SetObjectArrayElement(out, 1, ints(env, flags, n));
  return out;
}

// The issue at WHICH put right (-1: every one that can be): {int[] values, String nick}.
JNIEXPORT jobjectArray JNICALL FN(nLegalFix)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values,
                                            jstring nick, jint which) {
  save_edit *e = edit(h);
  se_mon m;
  if (!draft(env, e, box, slot, values, nick, m)) return nullptr;
  if (which < 0) {
    lg_fix_all(e, &m);
  } else {
    lg_issue v[LG_MAX];
    if (which < lg_check(e, &m, v, LG_MAX)) lg_fix(e, &m, &v[which]);
  }
  return monOut(env, m);
}

// ---- STATS (stat_tools.h) ----

JNIEXPORT jstring JNICALL FN(nNatureEffect)(JNIEnv *env, jobject, jint nature) {
  char fx[32];
  return str(env, st_nature_effect(nature, fx, sizeof fx));
}
JNIEXPORT jint JNICALL FN(nNatureUp)(JNIEnv *, jobject, jint nature) { return st_nature_up(nature); }
JNIEXPORT jint JNICALL FN(nNatureDown)(JNIEnv *, jobject, jint nature) { return st_nature_down(nature); }

// The six stats now, then each one's least, then each one's most: 18 ints.
JNIEXPORT jintArray JNICALL FN(nStats)(JNIEnv *env, jobject, jintArray base, jintArray ivs, jintArray evs, jint level,
                                      jint nature) {
  int b[6], iv[6], ev[6], out[18];
  if (!six(env, base, b) || !six(env, ivs, iv) || !six(env, evs, ev)) return nullptr;
  st_stats(b, iv, ev, level, nature, out);
  for (int i = 0; i < 6; i++)
    out[6 + i] = st_stat_min(b, i, level, nature), out[12 + i] = st_stat_max(b, i, level, nature);
  return ints(env, out, 18);
}

JNIEXPORT jobjectArray JNICALL FN(nRoleNames)(JNIEnv *env, jobject) {
  const char *v[ROLE_COUNT];
  for (int r = 0; r < ROLE_COUNT; r++) v[r] = st_role_name(r);
  return strings(env, v, ROLE_COUNT);
}
// ROLE's spread for BASE, then its nature: 7 ints.
JNIEXPORT jintArray JNICALL FN(nRoleSpread)(JNIEnv *env, jobject, jint role, jintArray base) {
  int b[6], out[7];
  if (!six(env, base, b)) return nullptr;
  st_role_spread(role, b, out, &out[6]);
  return ints(env, out, 7);
}
JNIEXPORT jstring JNICALL FN(nSpreadText)(JNIEnv *env, jobject, jintArray evs) {
  int v[6];
  char buf[64];
  return six(env, evs, v) ? str(env, st_spread_text(v, buf, sizeof buf)) : nullptr;
}
JNIEXPORT jint JNICALL FN(nBestRole)(JNIEnv *env, jobject, jintArray base) {
  int b[6];
  return six(env, base, b) ? st_best_role(b) : 0;
}
// Up to 3 natures for BASE (COUNTS: each nature's uses in its sets, 25 ints), then a 1 for each from the sets.
JNIEXPORT jintArray JNICALL FN(nRecommend)(JNIEnv *env, jobject, jintArray base, jintArray counts) {
  int b[6], c[25] = {0}, rec[3], out[6];
  bool from[3] = {false};
  if (!six(env, base, b)) return nullptr;
  if (counts && env->GetArrayLength(counts) == 25) env->GetIntArrayRegion(counts, 0, 25, reinterpret_cast<jint *>(c));
  int n = st_recommend(b, c, rec, from);
  for (int i = 0; i < n; i++) out[i] = rec[i], out[n + i] = from[i];
  return ints(env, out, n * 2);
}
JNIEXPORT jintArray JNICALL FN(nIngameNatures)(JNIEnv *env, jobject, jintArray base, jboolean mixed) {
  int b[6], out[4];
  if (!six(env, base, b)) return nullptr;
  return ints(env, out, st_ingame_natures(b, mixed, out));
}

// ---- HIDDEN POWER (presets.h) ----

JNIEXPORT jint JNICALL FN(nHpType)(JNIEnv *env, jobject, jintArray ivs) {
  int v[6];
  return six(env, ivs, v) ? preset_hp_type(v) : 0;
}
JNIEXPORT jint JNICALL FN(nHpPower)(JNIEnv *env, jobject, jintArray ivs) {
  int v[6];
  return six(env, ivs, v) ? preset_hp_power(v) : 0;
}
JNIEXPORT jstring JNICALL FN(nHpTypeName)(JNIEnv *env, jobject, jint type) { return str(env, preset_hp_type_name(type)); }
JNIEXPORT jintArray JNICALL FN(nHpSet)(JNIEnv *env, jobject, jintArray ivs, jint type) {
  int v[6];
  if (!six(env, ivs, v)) return nullptr;
  preset_hp_set(v, type);
  return ints(env, v, 6);
}

// ---- PRESETS (presets.h): the app's presets folder, as the desktop's <data>/presets ----

JNIEXPORT jint JNICALL FN(nPresetsLoad)(JNIEnv *env, jobject, jstring dir) {
  std::lock_guard<std::mutex> lock(gSetsLock);
  presets_free(&gSets);
  const char *d = env->GetStringUTFChars(dir, nullptr);
  presets_load_dir(d, &gSets);
  env->ReleaseStringUTFChars(dir, d);
  return gSets.count;
}
// GET SETS into DIR (the network: off the UI thread). What happened.
JNIEXPORT jstring JNICALL FN(nPresetsFetch)(JNIEnv *env, jobject, jstring dir) {
  const char *d = env->GetStringUTFChars(dir, nullptr);
  char msg[160] = "";
  presets_fetch(d, nullptr, nullptr, msg, sizeof msg);
  env->ReleaseStringUTFChars(dir, d);
  return str(env, msg);
}
// IMPORT SETS: FILE (the app's copy of what the player picked, named as it was) into DIR. What happened.
JNIEXPORT jstring JNICALL FN(nPresetsImport)(JNIEnv *env, jobject, jstring file, jstring dir) {
  const char *f = env->GetStringUTFChars(file, nullptr), *d = env->GetStringUTFChars(dir, nullptr);
  char msg[160] = "";
  presets_import(f, d, msg, sizeof msg);
  env->ReleaseStringUTFChars(file, f);
  env->ReleaseStringUTFChars(dir, d);
  return str(env, msg);
}
// Every loaded set's {int[] gens, String[] formats, String[] names, String[] items, String[] natures}.
JNIEXPORT jobjectArray JNICALL FN(nPresetsInfo)(JNIEnv *env, jobject) {
  std::lock_guard<std::mutex> lock(gSetsLock);
  int n = gSets.count;
  jobjectArray out = objects(env, 5);
  int *gens = static_cast<int *>(malloc(sizeof(int) * (n > 0 ? n : 1)));
  jclass s = env->FindClass("java/lang/String");
  jobjectArray cols[4];
  for (auto &c : cols) c = env->NewObjectArray(n, s, nullptr);
  for (int i = 0; i < n; i++) {
    const preset &p = gSets.v[i];
    if (gens) gens[i] = p.gen;
    const char *v[4] = {p.format, p.name, p.item, p.nature};
    for (int k = 0; k < 4; k++) {
      jstring t = env->NewStringUTF(v[k]);
      env->SetObjectArrayElement(cols[k], i, t);
      env->DeleteLocalRef(t);
    }
  }
  env->SetObjectArrayElement(out, 0, ints(env, gens, gens ? n : 0));
  free(gens);
  for (int k = 0; k < 4; k++) env->SetObjectArrayElement(out, k + 1, cols[k]);
  return out;
}
// The loaded sets for the species named SPECIES (a form's count for its base species).
JNIEXPORT jintArray JNICALL FN(nPresetsFor)(JNIEnv *env, jobject, jstring species) {
  std::lock_guard<std::mutex> lock(gSetsLock);
  const char *sp = env->GetStringUTFChars(species, nullptr);
  int *hits = static_cast<int *>(malloc(sizeof(int) * (gSets.count > 0 ? gSets.count : 1))), n = 0;
  for (int i = 0; hits && *sp && i < gSets.count; i++)
    if (preset_for(&gSets.v[i], sp)) hits[n++] = i;
  env->ReleaseStringUTFChars(species, sp);
  jintArray out = ints(env, hits, n);
  free(hits);
  return out;
}
// PASTE SET: TEXT's sets (for generation GEN), the first kept for nPresetApply's -1. How many it had.
JNIEXPORT jint JNICALL FN(nPresetsPaste)(JNIEnv *env, jobject, jstring text, jint gen) {
  std::lock_guard<std::mutex> lock(gSetsLock);
  presets_free(&gPaste);
  const char *t = env->GetStringUTFChars(text, nullptr);
  presets_parse("paste.txt", t, strlen(t), gen, &gPaste);
  env->ReleaseStringUTFChars(text, t);
  return gPaste.count;
}
// Set WHICH (-1: the pasted one) filled into the Pokemon being changed, keeping its PARTS (presets.h's PART_), as
// the desktop's editor_fill: {int[] values, String nick, String[] what this game can't do, int[] {how many filled, the
// set's moves}, String[] a line each: "why|level|name" of a move left out (move_picks.h's MP_*), empty for another}.
JNIEXPORT jobjectArray JNICALL FN(nPresetApply)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values,
                                               jstring nick, jint which, jint parts) {
  save_edit *e = edit(h);
  se_mon m;
  if (!draft(env, e, box, slot, values, nick, m)) return nullptr;
  std::lock_guard<std::mutex> lock(gSetsLock);
  const preset_list &list = which < 0 ? gPaste : gSets;
  int at = which < 0 ? 0 : which;
  if (at >= list.count) return nullptr;
  se_mon next = m;
  preset_notes notes{};
  int filled = preset_apply(e, &list.v[at], &next, &notes);
  if (filled) preset_take(&m, &next, parts);
  preset_notes_keep(&notes, parts);
  const char *lines[PRESET_NOTES];
  for (int i = 0; i < notes.count; i++) lines[i] = notes.line[i];
  char left[PRESET_NOTES][64];
  const char *bad[PRESET_NOTES];
  for (int i = 0; i < notes.count; i++) {
    snprintf(left[i], sizeof left[i], "%d|%d|%s", notes.why[i], notes.level[i], notes.move[i]);
    bad[i] = notes.why[i] ? left[i] : nullptr;
  }
  int counts[2] = {filled, notes.moves};
  jobjectArray mon = monOut(env, m), out = objects(env, 5);
  env->SetObjectArrayElement(out, 0, env->GetObjectArrayElement(mon, 0));
  env->SetObjectArrayElement(out, 1, env->GetObjectArrayElement(mon, 1));
  env->SetObjectArrayElement(out, 2, strings(env, lines, notes.count));
  env->SetObjectArrayElement(out, 3, ints(env, counts, 2));
  env->SetObjectArrayElement(out, 4, strings(env, bad, notes.count));
  return out;
}
// COPY AS SHOWDOWN: the Pokemon being changed as Showdown writes a set (PASTE SET reads it back).
JNIEXPORT jstring JNICALL FN(nPresetExport)(JNIEnv *env, jobject, jlong h, jint box, jint slot, jintArray values,
                                           jstring nick) {
  save_edit *e = edit(h);
  se_mon m;
  if (!draft(env, e, box, slot, values, nick, m)) return nullptr;
  char text[1024] = "";
  preset_export(e, &m, text, sizeof text);
  return str(env, text);
}

}  // extern "C"
