// JNI glue: MainActivity's native methods call the engine's C interface; reply lines come back
// through MainActivity.onEngine on the engine thread.
#include <jni.h>
#include "ctu_capi.h"

static JavaVM* vm = nullptr;
static jobject activity = nullptr;
static jmethodID onEngine = nullptr;

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM* v, void*) { vm = v; return JNI_VERSION_1_6; }

static void callback(int ch, const char* line, void*) {
  JNIEnv* env = nullptr;
  if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) vm->AttachCurrentThread(&env, nullptr);
  jobject act = activity;
  if (!env || !act) return;
  jstring s = env->NewStringUTF(line);
  env->CallVoidMethod(act, onEngine, ch, s);
  env->DeleteLocalRef(s);
  if (env->ExceptionCheck()) env->ExceptionClear();
}

extern "C" JNIEXPORT void JNICALL Java_vn_qvtek_cotuongup_MainActivity_nativeInit(JNIEnv* env, jobject self) {
  jobject old = activity;
  activity = env->NewGlobalRef(self);
  if (old) env->DeleteGlobalRef(old);
  onEngine = env->GetMethodID(env->GetObjectClass(self), "onEngine", "(ILjava/lang/String;)V");
  ctu_init(callback, nullptr);
}
extern "C" JNIEXPORT void JNICALL Java_vn_qvtek_cotuongup_MainActivity_nativePost(JNIEnv* env, jobject, jint ch, jstring req) {
  const char* s = env->GetStringUTFChars(req, nullptr);
  ctu_post(ch, s);
  env->ReleaseStringUTFChars(req, s);
}
extern "C" JNIEXPORT void JNICALL Java_vn_qvtek_cotuongup_MainActivity_nativeStop(JNIEnv*, jobject, jint ch) { ctu_stop(ch); }
extern "C" JNIEXPORT jint JNICALL Java_vn_qvtek_cotuongup_MainActivity_nativeThreads(JNIEnv*, jobject) { return ctu_threads(); }
