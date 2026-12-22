#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <unistd.h>
#include <atomic>
#include <thread>
#include <chrono>

#define LOG_TAG "ModExt"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static std::atomic<bool> g_running{true};

static void worker_thread() {
    for (int i = 0; i < 60; ++i) {
        void* h = dlopen("libil2cpp.so", RTLD_NOW | RTLD_LOCAL);
        if (h) {
            LOGI("il2cpp ready at %d", i);
            break;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    LOGI("worker alive");
    while (g_running.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("JNI_OnLoad");
    std::thread(worker_thread).detach();
    return JNI_VERSION_1_6;
}
