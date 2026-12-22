#include "../Include/KittyMemory/MemoryPatch.h"
#include "../Include/ImGui.h"
#include "../Include/RemapTools.h"
#include "../Include/Drawing.h"
#include "../Include/Unity.h"
#include <vector>
#include <algorithm>
#include <unistd.h>
#include <dlfcn.h>

bool isLibLoaded(const char *libraryName) {
    char line[512] = {0};
    FILE *fp = fopen("/proc/self/maps", "rt");
    if (fp != nullptr) {
        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, libraryName)) {
                fclose(fp);
                return true;
            }
        }
        fclose(fp);
    }
    return false;
}

bool showMenu = true;

bool noCdDash = false;
bool noAds = false;
bool unlimGold = false;
bool unlimHealth = false;
bool noClip = false;
bool telekill = false;
bool espBox2D = false;

#define OFFSET_DASH_UPDATE      0x15756CC
#define OFFSET_NO_ADS           0x159B9F4
#define OFFSET_AN_TIEN          0x15732E4
#define OFFSET_BUY_DIAMONDS     0x156C8B8
#define OFFSET_IDIE             0x15796DC
#define OFFSET_NINJA_DIES       0x1579D80
#define OFFSET_SET_TRIGGER      0x2BE1F80
#define OFFSET_FITIEU_UPDATE    0x15687B4
#define OFFSET_ENEMY_UPDATE     0x1553894
#define OFFSET_GET_TRANSFORM    0x2B86D10
#define OFFSET_GET_POSITION     0x2B95720
#define OFFSET_SET_POSITION     0x2B957F4
#define OFFSET_GET_MAIN_CAM     0x2B5AA6C
#define OFFSET_WORLD_TO_SCREEN  0x2B5A7F4

void* (*get_transform)(void* component) = nullptr;
Vector3 (*get_position)(void* transform) = nullptr;
void (*set_position)(void* transform, Vector3 value) = nullptr;
void* (*get_main_camera)() = nullptr;
Vector3 (*WorldToScreenPoint)(void* camera, Vector3 pos) = nullptr;
void (*set_isTrigger)(void* collider, bool value) = nullptr;
void (*BuyDiamonds)(void* instance) = nullptr;

std::vector<void*> enemies;

void (*old_NinjaUpdate)(void* instance) = nullptr;
void NinjaUpdate(void* instance) {
    if (instance != nullptr) {
        if (noCdDash) {
            *(float*)((uint64_t)instance + 0x220) = 0.0f;
            *(int*)((uint64_t)instance + 0xE8) = 1;
        }
        if (noClip) {
            *(float*)((uint64_t)instance + 0xAC) = 0.0f;
            void* col = *(void**)((uint64_t)instance + 0x28);
            if (col != nullptr && set_isTrigger != nullptr) {
                set_isTrigger(col, true);
            }
        }
    }
    if (old_NinjaUpdate) old_NinjaUpdate(instance);
}

void (*old_AnTien)(void* instance, int t, void* p) = nullptr;
void AnTien(void* instance, int t, void* p) {
    if (unlimGold) {
        t = 99999;
    }
    if (old_AnTien) old_AnTien(instance, t, p);
}

void (*old_EnemyUpdate)(void* instance) = nullptr;
void EnemyUpdate(void* instance) {
    if (instance != nullptr) {
        if (std::find(enemies.begin(), enemies.end(), instance) == enemies.end()) {
            enemies.push_back(instance);
        }
    }
    if (old_EnemyUpdate) old_EnemyUpdate(instance);
}

void (*old_FiTieuUpdate)(void* instance) = nullptr;
void FiTieuUpdate(void* instance) {
    if (telekill && instance != nullptr && !enemies.empty()) {
        void* enemy = enemies.back();
        if (enemy != nullptr && get_transform && get_position && set_position) {
            void* enemyTrans = get_transform(enemy);
            void* fiTrans = get_transform(instance);
            if (enemyTrans != nullptr && fiTrans != nullptr) {
                Vector3 enemyPos = get_position(enemyTrans);
                set_position(fiTrans, enemyPos);
            }
        }
    }
    if (old_FiTieuUpdate) old_FiTieuUpdate(instance);
}

void DrawMenu() {
    if (espBox2D && !enemies.empty() && get_main_camera && WorldToScreenPoint && get_transform && get_position) {
        void* cam = get_main_camera();
        if (cam != nullptr) {
            ImDrawList* draw = ImGui::GetBackgroundDrawList();
            float screenH = ImGui::GetIO().DisplaySize.y;
            for (void* enemy : enemies) {
                if (enemy == nullptr) continue;
                void* tr = get_transform(enemy);
                if (tr == nullptr) continue;
                Vector3 pos = get_position(tr);
                Vector3 screenPos = WorldToScreenPoint(cam, pos);
                if (screenPos.Z > 0) {
                    float x = screenPos.X;
                    float y = screenH - screenPos.Y;
                    draw->AddRect(ImVec2(x - 30, y - 60), ImVec2(x + 30, y + 15), IM_COL32(255, 0, 0, 255), 0.0f, 0, 3.0f);
                }
            }
        }
    }

    ImGui::GetIO().FontGlobalScale = 1.45f;

    if (!showMenu) {
        ImGui::SetNextWindowSize(ImVec2(160, 65), ImGuiCond_Always);
        ImGui::Begin("##OpenBtn", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.15f, 0.15f, 1.0f));
        if (ImGui::Button("OPEN VIP", ImVec2(-1, -1))) {
            showMenu = true;
        }
        ImGui::PopStyleColor();
        ImGui::End();
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(800, 480), ImGuiCond_FirstUseEver);
    ImGui::Begin("##VipPanel", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6);
    ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.0f, 1.0f), "Vip Panel By Ninja Arashi");
    ImGui::SameLine(ImGui::GetWindowWidth() - 58);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.15f, 0.15f, 1.0f));
    if (ImGui::Button("X", ImVec2(45, 40))) {
        showMenu = false;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Columns(2, "MainColumns", true);

    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[ PLAYER & COMBAT ]");
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Checkbox("No CD Dash", &noCdDash);
    ImGui::Spacing();
    ImGui::Spacing();

    if (ImGui::Checkbox("Unlimited Health", &unlimHealth)) {
        if (unlimHealth) {
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_IDIE, "C0 03 5F D6").Modify();
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_NINJA_DIES, "C0 03 5F D6").Modify();
        } else {
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_IDIE, "C0 03 5F D6").Restore();
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_NINJA_DIES, "C0 03 5F D6").Restore();
        }
    }
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Checkbox("No Clip (Wallhack)", &noClip);
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Checkbox("Telekill (Shuriken)", &telekill);

    ImGui::NextColumn();
    ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.5f, 1.0f), "[ SHOP & VISUALS ]");
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Checkbox("Unlimited Gold (99999)", &unlimGold);
    ImGui::Spacing();
    ImGui::Spacing();

    if (ImGui::Checkbox("No Ads", &noAds)) {
        if (noAds) {
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_NO_ADS, "00 00 80 D2 C0 03 5F D6").Modify();
        } else {
            MemoryPatch::createWithHex("libil2cpp.so", OFFSET_NO_ADS, "00 00 80 D2 C0 03 5F D6").Restore();
        }
    }
    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::Checkbox("ESP Box 2D", &espBox2D);
    ImGui::Spacing();
    ImGui::Spacing();

    if (ImGui::Button("Get 2000 Diamonds", ImVec2(-1, 50))) {
        if (BuyDiamonds != nullptr) {
            BuyDiamonds(nullptr);
        }
    }

    ImGui::Columns(1);
    ImGui::End();
}

void *thread(void *) {
    while (!isLibLoaded("libil2cpp.so")) {
        usleep(500000);
    }
    sleep(2);

    initModMenu((void *)DrawMenu);

    uintptr_t dashAddr  = getAbsoluteAddress("libil2cpp.so", OFFSET_DASH_UPDATE);
    uintptr_t goldAddr  = getAbsoluteAddress("libil2cpp.so", OFFSET_AN_TIEN);
    uintptr_t enemyAddr = getAbsoluteAddress("libil2cpp.so", OFFSET_ENEMY_UPDATE);
    uintptr_t fiAddr    = getAbsoluteAddress("libil2cpp.so", OFFSET_FITIEU_UPDATE);

    get_transform      = (void* (*)(void*)) getAbsoluteAddress("libil2cpp.so", OFFSET_GET_TRANSFORM);
    get_position       = (Vector3 (*)(void*)) getAbsoluteAddress("libil2cpp.so", OFFSET_GET_POSITION);
    set_position       = (void (*)(void*, Vector3)) getAbsoluteAddress("libil2cpp.so", OFFSET_SET_POSITION);
    get_main_camera    = (void* (*)()) getAbsoluteAddress("libil2cpp.so", OFFSET_GET_MAIN_CAM);
    WorldToScreenPoint = (Vector3 (*)(void*, Vector3)) getAbsoluteAddress("libil2cpp.so", OFFSET_WORLD_TO_SCREEN);
    set_isTrigger      = (void (*)(void*, bool)) getAbsoluteAddress("libil2cpp.so", OFFSET_SET_TRIGGER);
    BuyDiamonds        = (void (*)(void*)) getAbsoluteAddress("libil2cpp.so", OFFSET_BUY_DIAMONDS);

    if (dashAddr != 0)  DobbyHook((void*)dashAddr, (void*)NinjaUpdate, (void**)&old_NinjaUpdate);
    if (goldAddr != 0)  DobbyHook((void*)goldAddr, (void*)AnTien, (void**)&old_AnTien);
    if (enemyAddr != 0) DobbyHook((void*)enemyAddr, (void*)EnemyUpdate, (void**)&old_EnemyUpdate);
    if (fiAddr != 0)    DobbyHook((void*)fiAddr, (void*)FiTieuUpdate, (void**)&old_FiTieuUpdate);

    pthread_exit(0);
}

extern "C" {
    JavaVM *jvm = nullptr;
    JNIEnv *env = nullptr;

    __attribute__((visibility ("default")))
    jint loadJNI(JavaVM *vm) {
        jvm = vm;
        vm->AttachCurrentThread(&env, nullptr);
        return JNI_VERSION_1_6;
    }
}

__attribute__((constructor))
void init() {
    pthread_t t;
    pthread_create(&t, nullptr, thread, nullptr);
    RemapTools::RemapLibrary("libLoader.so");
}
