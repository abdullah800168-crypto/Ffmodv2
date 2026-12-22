#include <jni.h>
#include <android/log.h>

#define LOG_TAG "CDPanel"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("CDPanel JNI_OnLoad - library loaded successfully");
    return JNI_VERSION_1_6;
}
