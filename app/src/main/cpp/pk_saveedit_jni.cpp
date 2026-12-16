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

#include "save_edit.h"

namespace {

// A Pokemon as kMonInts ints: species, level, nature, held, ability, moves[4], ivs[6], evs[6], shiny, egg, hp, maxHp
// (the 3DS bridge's 25, pk_save3ds_jni.cpp), then extras, friendship, ppUps[4], exp, origin, tid, metGame, metLevel,
// noIvs, ball. Its nickname and OT name come from nMonText.
constexpr int kMonInts = 38;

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
}

// The fields the editor changes, from V; the read-only ones (hp, maxHp, extras, origin and where it came from, noIvs)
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
}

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
  char why[256] = "";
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

}  // extern "C"
