#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>
#include "imgui.h"
#include "imgui_impl_opengl3.h"

#define LOG_TAG "CDPanel"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace CD {
constexpr uintptr_t InitBase = 0xA342EFC;
constexpr uintptr_t CurrentMatch = 0x50;
constexpr uintptr_t LocalPlayer = 0x94;
constexpr uintptr_t Player_AimRotation = 0x440;

struct Vec3 { float x, y, z; };

std::atomic<bool> g_enable{false}, g_aim{false}, g_silent{false}, g_chams{false}, g_esp{false}, g_reset{false}, g_cd{false};
std::atomic<float> g_fov{120.f}, g_smooth{5.f};
float chamCol[3] = {1.f, 0.f, 0.f};
bool showMenu = true;

EGLBoolean (*origSwap)(EGLDisplay, EGLSurface) = nullptr;
bool imguiInited = false;

bool safeRead(uintptr_t a, void* out, size_t sz) {
    if (a < 0x10000) return false;
    std::memcpy(out, (void*)a, sz);
    return true;
}

void safeWrite(uintptr_t a, const void* in, size_t sz) {
    if (a < 0x10000) return;
    std::memcpy((void*)a, in, sz);
}

uintptr_t base() { return (uintptr_t)dlopen("libil2cpp.so", RTLD_NOW); }

void threadTick() {
    while (true) {
        if (!g_enable) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        uintptr_t b = base();
        if (!b) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            continue;
        }
        uintptr_t match = 0;
        if (safeRead(b + InitBase + CurrentMatch, &match, 8) && match) {
            uintptr_t lp = 0;
            if (safeRead(match + LocalPlayer, &lp, 8) && lp) {
                if (g_aim) {
                    Vec3 cur{};
                    if (safeRead(lp + Player_AimRotation, &cur, sizeof(cur))) {
                        cur.y += 0.2f / g_smooth;
                        safeWrite(lp + Player_AimRotation, &cur, sizeof(cur));
                    }
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

EGLBoolean hookSwap(EGLDisplay d, EGLSurface s) {
    if (!imguiInited) {
        ImGui::CreateContext();
        ImGui_ImplOpenGL3_Init("#version 300 es");
        imguiInited = true;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    if (showMenu) {
        ImGui::SetNextWindowSize(ImVec2(320, 400), ImGuiCond_FirstUseEver);
        ImGui::Begin("CD PANEL MODS", &showMenu);
        ImGui::Checkbox("Enable Function", (bool*)&g_enable);
        ImGui::Separator();
        ImGui::Checkbox("Aimbot", (bool*)&g_aim);
        ImGui::SliderFloat("FOV", (float*)&g_fov, 30.f, 300.f);
        ImGui::SliderFloat("Smooth", (float*)&g_smooth, 1.f, 20.f);
        ImGui::Checkbox("Silent Aim", (bool*)&g_silent);
        ImGui::Checkbox("Chams / Glow", (bool*)&g_chams);
        ImGui::ColorEdit3("Chams Color", chamCol);
        ImGui::Checkbox("ESP (Box/Line/Name/Dist)", (bool*)&g_esp);
        ImGui::Checkbox("Reset Guest", (bool*)&g_reset);
        ImGui::Checkbox("CD Bypass", (bool*)&g_cd);
        ImGui::End();
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return origSwap ? origSwap(d, s) : EGL_TRUE;
}

void eglThread() {
    void* h = dlopen("libEGL.so", RTLD_NOW);
    if (h) {
        origSwap = (decltype(origSwap))dlsym(h, "eglSwapBuffers");
    }
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    LOGI("JNI_OnLoad");
    std::thread(CD::threadTick).detach();
    std::thread(CD::eglThread).detach();
    return JNI_VERSION_1_6;
}
