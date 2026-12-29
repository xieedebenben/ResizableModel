// 非 arm64-v8a 架构的占位实现：项目内只提供了 arm64-v8a 的 OSG 静态库。
// 保留这些 JNI 符号，避免其它 ABI 打包时链接失败。
#include <jni.h>

extern "C" {

JNIEXPORT jstring JNICALL
Java_com_benben_osgnativelib_NativeLib_stringFromJNI(JNIEnv* env, jobject) {
    return env->NewStringUTF("Hello from C++");
}

JNIEXPORT jlong JNICALL
Java_com_benben_osgnativelib_OsgNative_createView(JNIEnv*, jclass, jstring) {
    return 0;
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_init(JNIEnv*, jclass, jlong, jint, jint, jint, jint) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_step(JNIEnv*, jclass, jlong) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_onResume(JNIEnv*, jclass, jlong) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_onPause(JNIEnv*, jclass, jlong) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseButtonPressEvent(JNIEnv*, jclass, jlong, jfloat, jfloat, jint) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseButtonReleaseEvent(JNIEnv*, jclass, jlong, jfloat, jfloat, jint) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_mouseMoveEvent(JNIEnv*, jclass, jlong, jfloat, jfloat) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_keyboardDown(JNIEnv*, jclass, jlong, jint) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_keyboardUp(JNIEnv*, jclass, jlong, jint) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_setViewFollowMachine(JNIEnv*, jclass, jlong, jint) {
}

JNIEXPORT jstring JNICALL
Java_com_benben_osgnativelib_OsgNative_pick2(JNIEnv* env, jclass, jlong, jfloat, jfloat, jint) {
    return env->NewStringUTF("");
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_releasePick(JNIEnv*, jclass, jlong) {
}

JNIEXPORT jfloat JNICALL
Java_com_benben_osgnativelib_OsgNative_upSelectShifting(JNIEnv*, jclass, jlong, jfloat shifting, jint) {
    return shifting;
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_selectObject(JNIEnv*, jclass, jlong, jstring) {
}

JNIEXPORT void JNICALL
Java_com_benben_osgnativelib_OsgNative_selectModelPart(JNIEnv*, jclass, jlong, jint, jint) {
}

}  // extern "C"
