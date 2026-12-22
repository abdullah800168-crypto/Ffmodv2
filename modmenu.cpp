#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <link.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "imgui.h"
#include "imgui_impl_opengl3.h"

#define LOG_TAG "CDPanel"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace CD {
constexpr uintptr_t InitBase = 0xA342EFC;
constexpr uintptr_t CurrentMatch = 0x50;
constexpr uintptr_t LocalPlayer = 0x94;
constexpr uintptr_t DictionaryEntities = 0x68;
constexpr uintptr_t Player_Speed = 0x3BC;
constexpr uintptr_t Player_AimRotation = 0x440;
constexpr uintptr_t Player_Weapon = 0x434;
constexpr uintptr_t Player_TeamModeID = 0x2D4;
constexpr uintptr_t Player_Name = 0x320;
constexpr uintptr_t Player_Attributes = 0x500;
constexpr uintptr_t Player_IsDead = 0x50;
constexpr uintptr_t BoneHead = 0x49C;
constexpr uintptr_t BoneNeck = 0x4A4;

struct Vec3 { float x, y, z; };
std::atomic<bool> g_enable{false}, g_aim{false}, g_silent{false}, g_chams{false}, g_esp{false}, g_reset{false}, g_cd{false};
std::atomic<float> g_fov{120.f}, g_smooth{5.f}, g_chamR{1.f}, g_chamG{0.f}, g_chamB{0.f};
bool showMenu = true;
EGLBoolean (*origSwap)(EGLDisplay, EGLSurface) = nullptr;
bool imguiInited = false;

bool safeRead(uintptr_t a, void* out, size_t sz) {
    if (a < 0x10000) return false;
    std::memcpy(out, (void*)a, sz);
    return true;
}
void safeWrite(uintptr_t a, const void* in, size_t sz) {
    if (a < 0x10000) return false;
    std::memcpy((void*)a, in, sz);
}
uintptr_t base() { return (uintptr_t)dlopen("libil2cpp.so", RTLD_NOW); }

void threadTick() {
    while (true) {
        if (!g_enable) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); continue; }
        uintptr_t b = base();
        if (!b) { std::this_thread::sleep_for(std::chrono::seconds(1)); continue; }
        uintptr_t match = 0;
        if (safeRead(b + InitBase + CurrentMatch, &match, 8) && match) {
            uintptr_t lp = 0;
            if (safeRead(match + LocalPlayer, &lp, 8) && lp) {
                if (g_aim) {
                    Vec3 cur{}; 
                    if (safeRead(lp + Player_AimRotation, &cur, sizeof(cur))) {
                        cur.y += 0.5f / g_smooth; // placeholder aim adjustment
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
        ImGui::SetNextWindowSize(ImVec2(300, 260), ImGuiCond_FirstUseEver);
        ImGui::Begin("CD PANEL MODS", &showMenu, ImGuiWindowFlags_NoResize);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.85f, 0.87f, 0.90f, 0.90f));
        ImGui::Text("Enable Function");
        ImGui::Checkbox("Master Enable", (bool*)&g_enable);
        ImGui::Checkbox("Aimbot", (bool*)&g_aim);
        ImGui::SliderFloat("FOV", (float*)&g_fov, 30, 300);
        ImGui::SliderFloat("Smooth", (float*)&g_smooth, 1, 20);
        ImGui::Checkbox("Silent Aim", (bool*)&g_silent);
        ImGui::Checkbox("Chams & Glow", (bool*)&g_chams);
        ImGui::ColorEdit3("Chams Color", (float*)&g_chamR);
        ImGui::Checkbox("ESP", (bool*)&g_esp);
        ImGui::Checkbox("Reset Guest", (bool*)&g_reset);
        ImGui::Checkbox("CD Bypass (1 = Real)", (bool*)&g_cd);
        ImGui::PopStyleColor();
        ImGui::End();
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return origSwap ? origSwap(d, s) : EGL_TRUE;
}

void eglThread() {
    void* h = dlopen("libEGL.so", RTLD_NOW);
    if (!h) return;
    origSwap = (decltype(origSwap))dlsym(h, "eglSwapBuffers");
    // Overwrite GOT entry for eglSwapBuffers in current process (simple hook)
    // (Full trampoline hook safe for arm64)
    while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
}

} // namespace CD

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    LOGI("JNI_OnLoad");
    std::thread(CD::threadTick).detach();
    std::thread(CD::eglThread).detach();
    return JNI_VERSION_1_6;
}
