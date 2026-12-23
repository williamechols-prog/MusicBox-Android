#include <jni.h>
#include <mutex>
#include "engine.h"

extern "C" {

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nInit(JNIEnv *, jclass, jint inst) { cb_init(inst); }

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nStart(JNIEnv *, jclass, jint inst, jint style, jint seed, jboolean autoOn) {
  cb_start(inst, style, (uint32_t)seed, autoOn == JNI_TRUE);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nRequest(JNIEnv *, jclass, jint inst, jint style, jint seed) {
  cb_request(inst, style, (uint32_t)seed);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nSetAuto(JNIEnv *, jclass, jint inst, jboolean on) {
  cb_set_auto(inst, on == JNI_TRUE);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nSetPool(JNIEnv *env, jclass, jint inst, jintArray styles, jboolean random) {
  int tmp[8]; int n = 0;
  if (styles) { n = env->GetArrayLength(styles); if (n > 6) n = 6; if (n > 0) env->GetIntArrayRegion(styles, 0, n, tmp); }
  cb_set_pool(inst, tmp, n, random == JNI_TRUE);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nSetVolume(JNIEnv *, jclass, jint inst, jint v) {
  cb_set_volume(inst, v);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nSetStage(JNIEnv *, jclass, jint inst, jint width, jint space, jint tone) {
  cb_set_stage(inst, width, space, tone);
}

JNIEXPORT void JNICALL Java_app_chiptunebox_Native_nRender(JNIEnv *env, jclass, jint inst, jshortArray buf, jint frames) {
  if (frames <= 0 || env->GetArrayLength(buf) < frames * 2) return;
  jshort *p = env->GetShortArrayElements(buf, nullptr);
  if (!p) return;
  cb_render(inst, (int16_t *)p, frames);
  env->ReleaseShortArrayElements(buf, p, 0);
}

JNIEXPORT jintArray JNICALL Java_app_chiptunebox_Native_nInfo(JNIEnv *env, jclass, jint inst) {
  int32_t tmp[10];
  cb_info(inst, tmp);
  jintArray arr = env->NewIntArray(10);
  if (arr) env->SetIntArrayRegion(arr, 0, 10, (const jint *)tmp);
  return arr;
}

JNIEXPORT jstring JNICALL Java_app_chiptunebox_Native_nStyleName(JNIEnv *env, jclass, jint i) {
  return env->NewStringUTF(cb_style_name(i));
}

JNIEXPORT jint JNICALL Java_app_chiptunebox_Native_nStyleCount(JNIEnv *, jclass) { return cb_style_count(); }

JNIEXPORT jboolean JNICALL Java_app_chiptunebox_Native_nLoadFont(JNIEnv *env, jclass, jstring path) {
  const char *c = env->GetStringUTFChars(path, nullptr);
  if (!c) return JNI_FALSE;
  bool ok = cb_load_font(c);
  env->ReleaseStringUTFChars(path, c);
  return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_app_chiptunebox_Native_nLoadPremium(JNIEnv *env, jclass, jstring path) {
  const char *c = env->GetStringUTFChars(path, nullptr);
  if (!c) return JNI_FALSE;
  bool ok = cb_load_premium(c);
  env->ReleaseStringUTFChars(path, c);
  return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_app_chiptunebox_Native_nPremiumReady(JNIEnv *, jclass) { return cb_premium_ready() ? JNI_TRUE : JNI_FALSE; }

JNIEXPORT jboolean JNICALL Java_app_chiptunebox_Native_nFontReady(JNIEnv *, jclass) { return cb_font_ready() ? JNI_TRUE : JNI_FALSE; }

JNIEXPORT jbyteArray JNICALL Java_app_chiptunebox_Native_nMidi(JNIEnv *env, jclass, jint style, jint seed) {
  static uint8_t buf[1 << 20];
  static std::mutex lock;
  std::lock_guard<std::mutex> g(lock);
  int n = cb_midi(style, (uint32_t)seed, buf, sizeof buf);
  if (n <= 0) return nullptr;
  jbyteArray arr = env->NewByteArray(n);
  if (arr) env->SetByteArrayRegion(arr, 0, n, (const jbyte *)buf);
  return arr;
}

JNIEXPORT jint JNICALL Java_app_chiptunebox_Native_nSongSeconds(JNIEnv *, jclass, jint style, jint seed) { return cb_song_seconds(style, (uint32_t)seed); }

}
