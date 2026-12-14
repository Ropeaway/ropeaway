// PLAYER: NATIVE 3DS's JNI (native3ds/Native3dsBridge.kt) over the desktop's loader of the bridge
// (linux/native3ds_bridge.c): the bridge (libropeaway_native3ds.so, Zakuro's console as a C library, built for arm64 by
// Gradle with -Ppokedaisy.native3ds=true) is loaded by its path when a game starts, never linked, so an APK without it
// still loads this one and simply has no NATIVE 3DS. Native3dsActivity's one game thread makes every call.

#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "native3ds_bridge.h"

static struct native3ds_bridge bridge;
static char create_error[512];

JNIEXPORT jstring JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nLoad(JNIEnv* env, jobject thiz, jstring jPath) {
    if (bridge.lib) return NULL;
    const char* path = (*env)->GetStringUTFChars(env, jPath, NULL);
    char why[400];
    bool ok = path && native3ds_bridge_load(&bridge, path, why, sizeof why);
    if (path) (*env)->ReleaseStringUTFChars(env, jPath, path);
    return ok ? NULL : (*env)->NewStringUTF(env, why);
}

JNIEXPORT jint JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nApi(JNIEnv* env, jobject thiz) {
    return bridge.lib ? (jint) bridge.api() : 0;
}

JNIEXPORT jdouble JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nAudioRate(JNIEnv* env, jobject thiz) {
    return bridge.lib ? bridge.audio_rate() : 0.0;
}

/* CACHE: where Zakuro keeps the pipelines it compiles for the GPU (XDG_CACHE_HOME: an app has no HOME of its own). */
JNIEXPORT jlong JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nCreate(JNIEnv* env, jobject thiz, jstring jRom, jstring jLibrary,
                                                        jstring jData, jstring jLog, jstring jCache, jint flags,
                                                        jint scale) {
    create_error[0] = 0;
    if (!bridge.lib) {
        snprintf(create_error, sizeof create_error, "%s isn't loaded", NATIVE3DS_BRIDGE_FILE);
        return 0;
    }
    const char* rom = (*env)->GetStringUTFChars(env, jRom, NULL);
    const char* library = (*env)->GetStringUTFChars(env, jLibrary, NULL);
    const char* data = (*env)->GetStringUTFChars(env, jData, NULL);
    const char* log = (*env)->GetStringUTFChars(env, jLog, NULL);
    const char* cache = (*env)->GetStringUTFChars(env, jCache, NULL);
    native3ds_console* c = NULL;
    if (rom && library && data && log && cache) {
        setenv("XDG_CACHE_HOME", cache, 1);
        c = bridge.create(rom, library, data, log, (uint32_t) flags, (uint32_t) scale, create_error,
                          sizeof create_error);
    }
    if (rom) (*env)->ReleaseStringUTFChars(env, jRom, rom);
    if (library) (*env)->ReleaseStringUTFChars(env, jLibrary, library);
    if (data) (*env)->ReleaseStringUTFChars(env, jData, data);
    if (log) (*env)->ReleaseStringUTFChars(env, jLog, log);
    if (cache) (*env)->ReleaseStringUTFChars(env, jCache, cache);
    return (jlong) (intptr_t) c;
}

JNIEXPORT jstring JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nCreateError(JNIEnv* env, jobject thiz) {
    return (*env)->NewStringUTF(env, create_error);
}

JNIEXPORT void JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nDestroy(JNIEnv* env, jobject thiz, jlong h) {
    if (bridge.lib && h) bridge.destroy((native3ds_console*) (intptr_t) h);
}

JNIEXPORT jint JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nFrame(JNIEnv* env, jobject thiz, jlong h) {
    return bridge.lib && h ? bridge.frame((native3ds_console*) (intptr_t) h) : NATIVE3DS_BROKEN;
}

/* SCREEN 0 (top) or 1 (touch) into OUT as ARGB ints: (width << 16) | height, 0 with no picture. OUT too small for it
 * is left as it was (the caller makes a bigger one from the size). */
JNIEXPORT jint JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nScreen(JNIEnv* env, jobject thiz, jlong h, jint which,
                                                        jintArray out) {
    if (!bridge.lib || !h) return 0;
    uint32_t w = 0, ht = 0;
    const uint8_t* rgba = bridge.screen((native3ds_console*) (intptr_t) h, which, &w, &ht);
    if (!rgba || !w || !ht || w > 0x7FFF || ht > 0xFFFF) return 0;
    size_t n = (size_t) w * ht;
    if (out && (size_t) (*env)->GetArrayLength(env, out) >= n) {
        jint* px = (*env)->GetPrimitiveArrayCritical(env, out, NULL);
        if (px) {
            native3ds_rgba_to_argb(rgba, (uint32_t*) px, n);
            (*env)->ReleasePrimitiveArrayCritical(env, out, px, 0);
        }
    }
    return (jint) (w << 16 | ht);
}

JNIEXPORT void JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nInput(JNIEnv* env, jobject thiz, jlong h, jint buttons,
                                                       jfloat circleX, jfloat circleY, jboolean touching,
                                                       jint touchX, jint touchY) {
    if (!bridge.lib || !h) return;
    bridge.input((native3ds_console*) (intptr_t) h, (uint32_t) buttons, circleX, circleY, touching ? 1 : 0,
                 touchX < 0 ? 0u : (uint32_t) touchX, touchY < 0 ? 0u : (uint32_t) touchY);
}

/* Up to FRAMES stereo pairs of the game's sound into OUT: the number of pairs. */
JNIEXPORT jint JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nAudio(JNIEnv* env, jobject thiz, jlong h, jshortArray out,
                                                       jint frames) {
    if (!bridge.lib || !h || !out || frames <= 0) return 0;
    jsize room = (*env)->GetArrayLength(env, out) / 2;
    if (frames > room) frames = room;
    jshort* s = (*env)->GetPrimitiveArrayCritical(env, out, NULL);
    if (!s) return 0;
    uint32_t n = bridge.audio((native3ds_console*) (intptr_t) h, (int16_t*) s, (uint32_t) frames);
    (*env)->ReleasePrimitiveArrayCritical(env, out, s, 0);
    return (jint) n;
}

JNIEXPORT jboolean JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nFlush(JNIEnv* env, jobject thiz, jlong h) {
    return bridge.lib && h && bridge.flush((native3ds_console*) (intptr_t) h) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nError(JNIEnv* env, jobject thiz, jlong h) {
    const char* why = bridge.lib && h ? bridge.error((native3ds_console*) (intptr_t) h) : "";
    return (*env)->NewStringUTF(env, why ? why : "");
}

JNIEXPORT jboolean JNICALL
Java_com_pokedaisy_app_native3ds_Native3dsBridge_nGpu(JNIEnv* env, jobject thiz, jlong h) {
    return bridge.lib && h && bridge.gpu((native3ds_console*) (intptr_t) h) ? JNI_TRUE : JNI_FALSE;
}
