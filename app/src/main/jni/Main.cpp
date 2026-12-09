#include <list>
#include <vector>
#include <cstring>
#include <cmath>
#include <pthread.h>
#include <thread>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "Dobby/dobby.h"

#define targetLibName OBFUSCATE("libil2cpp.so")

struct Vector3 { float x, y, z; };
struct Quaternion { float x, y, z, w; };

struct Il2CppArray {
    void *klass;
    void *monitor;
    void *bounds;
    uintptr_t max_length;
    void *vector[1];
};

MemoryPatch pGod, pFreeze, pInvis, pNoChase, pNoFall, pNoSpider;
bool fGod = false, fFreeze = false, fInvis = false, fNoChase = false;
bool flyMode = false, superSpeed = false, antiSpider = false, tpItems = false;
int flySpeed = 6;

Vector3 pPos = {0, 0, 0}, pFwd = {0, 0, 1};
bool hasPos = false;

void (*GetPos)(void *, Vector3 *);
void (*SetPos)(void *, Vector3 *);
void (*GetRot)(void *, Quaternion *);
void *(*GO_GetTransform)(void *gameObject);
Il2CppArray *(*GO_FindWithTag)(void *tagStr);
void *(*il2cpp_string_new)(const char *str);

void (*old_FPSFixedUpdate)(void *instance);
void hook_FPSFixedUpdate(void *instance) {
    if (!instance) { old_FPSFixedUpdate(instance); return; }
    void *cam = *(void **)((uintptr_t)instance + 0x38);
    void *tr = *(void **)((uintptr_t)instance + 0x68);
    if (tr && cam) {
        void *nPl = *(void **)((uintptr_t)tr + 0x10);
        void *nCam = *(void **)((uintptr_t)cam + 0x10);
        if (nPl && nCam) {
            GetPos(nPl, &pPos);
            Quaternion q = {0, 0, 0, 1};
            GetRot(nCam, &q);
            pFwd = { 2*(q.x*q.z + q.w*q.y), 2*(q.y*q.z - q.w*q.x), 1 - 2*(q.x*q.x + q.y*q.y) };
            hasPos = true;
        }
    }

    if (tpItems && hasPos && il2cpp_string_new && GO_FindWithTag) {
        tpItems = false;
        const char *tags[] = { "pickup", "Pickup", "pickUp", "item", "Item" };
        Vector3 base = { pPos.x + pFwd.x * 1.4f, pPos.y + 0.5f, pPos.z + pFwd.z * 1.4f };
        int c = 0;
        for (int tIdx = 0; tIdx < 5; tIdx++) {
            void *tag = il2cpp_string_new(tags[tIdx]);
            if (!tag) continue;
            Il2CppArray *arr = GO_FindWithTag(tag);
            if (arr && arr->max_length > 0 && arr->max_length < 500) {
                for (uintptr_t i = 0; i < arr->max_length; i++) {
                    uintptr_t go = (uintptr_t)arr->vector[i];
                    if (go > 0x10000000ULL && go < 0x8000000000ULL) {
                        uintptr_t itemTr = (uintptr_t)GO_GetTransform((void *)go);
                        if (itemTr > 0x10000000ULL && itemTr < 0x8000000000ULL) {
                            uintptr_t nat = *(uintptr_t *)(itemTr + 0x10);
                            if (nat > 0x10000000ULL && nat < 0x8000000000ULL) {
                                Vector3 t = { base.x + ((c % 6) - 2.5f) * 0.25f, base.y + ((c / 6) % 4) * 0.25f, base.z };
                                SetPos((void *)nat, &t);
                                c++;
                            }
                        }
                    }
                }
            }
        }
    }

    if (superSpeed && !flyMode) {
        *(float *)((uintptr_t)instance + 0x40) = 14.0f;
        *(float *)((uintptr_t)instance + 0x44) = 12.0f;
        *(float *)((uintptr_t)instance + 0x48) = 12.0f;
    }
    if (flyMode) {
        void *joy = *(void **)((uintptr_t)instance + 0x30);
        *(float *)((uintptr_t)instance + 0x84) = 0.0f;
        *(float *)((uintptr_t)instance + 0x88) = 0.0f;
        *(float *)((uintptr_t)instance + 0x8C) = 0.0f;
        *(float *)((uintptr_t)instance + 0xC0) = 0.0f;
        if (joy && cam && tr) {
            void *nPl = *(void **)((uintptr_t)tr + 0x10);
            void *nCam = *(void **)((uintptr_t)cam + 0x10);
            float jX = *(float *)((uintptr_t)joy + 0x30);
            float jY = *(float *)((uintptr_t)joy + 0x34);
            if (nPl && nCam && (fabsf(jX) > 0.01f || fabsf(jY) > 0.01f)) {
                Quaternion q = {0, 0, 0, 1};
                GetRot(nCam, &q);
                Vector3 f = { 2*(q.x*q.z + q.w*q.y), 2*(q.y*q.z - q.w*q.x), 1 - 2*(q.x*q.x + q.y*q.y) };
                Vector3 r = { 1 - 2*(q.y*q.y + q.z*q.z), 2*(q.x*q.y + q.w*q.z), 2*(q.x*q.z - q.w*q.y) };
                Vector3 pos = {0, 0, 0};
                GetPos(nPl, &pos);
                float sp = (float)(flySpeed > 0 ? flySpeed : 6) * 0.03f;
                pos.x += (f.x * jY + r.x * jX) * sp;
                pos.y += (f.y * jY + r.y * jX) * sp;
                pos.z += (f.z * jY + r.z * jX) * sp;
                SetPos(nPl, &pos);
            }
        }
        return;
    }
    old_FPSFixedUpdate(instance);
}

void *hack_thread(void *) {
    do { sleep(1); } while (!isLibraryLoaded(targetLibName));
    uintptr_t base = getLibraryAddress(targetLibName);
    void *handle = dlopen(targetLibName, RTLD_LAZY);
    if (handle) {
        il2cpp_string_new = (void *(*)(const char *))dlsym(handle, OBFUSCATE("il2cpp_string_new"));
    }
#if defined(__aarch64__)
    GetPos = (void (*)(void *, Vector3 *))(base + 0x2AAAA10);
    SetPos = (void (*)(void *, Vector3 *))(base + 0x2AAAADC);
    GetRot = (void (*)(void *, Quaternion *))(base + 0x2AAB138);
    GO_GetTransform = (void *(*)(void *))(base + 0x2A9F7A4);
    GO_FindWithTag = (Il2CppArray *(*)(void *))(base + 0x2A9FE6C);
    pGod = MemoryPatch::createWithHex(base + 0x145C468, OBFUSCATE("C0 03 5F D6"));
    pFreeze = MemoryPatch::createWithHex(base + 0x1455230, OBFUSCATE("C0 03 5F D6"));
    pInvis = MemoryPatch::createWithHex(base + 0x14D8C8C, OBFUSCATE("C0 03 5F D6"));
    pNoChase = MemoryPatch::createWithHex(base + 0x145C4FC, OBFUSCATE("C0 03 5F D6"));
    pNoFall = MemoryPatch::createWithHex(base + 0x14E756C, OBFUSCATE("C0 03 5F D6"));
    pNoSpider = MemoryPatch::createWithHex(base + 0x14E7C60, OBFUSCATE("C0 03 5F D6"));
    DobbyHook((void *)(base + 0x14E5034), (void *)hook_FPSFixedUpdate, (void **)&old_FPSFixedUpdate);
#endif
    return nullptr;
}

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    const char *features[] = {
        OBFUSCATE("Category_GOLDEN MOD • OGONI7"),
        OBFUSCATE("0_Toggle_Бессмертие (God Mode)"),
        OBFUSCATE("1_Toggle_Заморозка бабки"),
        OBFUSCATE("2_Toggle_Невидимость"),
        OBFUSCATE("3_Toggle_Отключить погоню"),
        OBFUSCATE("Category_GMOD NOCLIP И ПРЕДМЕТЫ"),
        OBFUSCATE("4_Toggle_Noclip (Полёт как в GMod)"),
        OBFUSCATE("5_SeekBar_Скорость полёта_1_15"),
        OBFUSCATE("6_Toggle_Супер-скорость бега (x3)"),
        OBFUSCATE("7_Toggle_Анти-паук (Подвал)"),
        OBFUSCATE("8_Button_Телепорт всех предметов ко мне"),
    };
    int total = sizeof(features) / sizeof(features[0]);
    jobjectArray ret = env->NewObjectArray(total, env->FindClass(OBFUSCATE("java/lang/String")), env->NewStringUTF(""));
    for (int i = 0; i < total; i++) env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));
    return ret;
}

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value, jlong Lvalue, jboolean boolean, jstring str) {
    switch (featNum) {
        case 0: fGod = boolean; if (fGod) pGod.Modify(); else pGod.Restore(); break;
        case 1: fFreeze = boolean; if (fFreeze) pFreeze.Modify(); else pFreeze.Restore(); break;
        case 2: fInvis = boolean; if (fInvis) pInvis.Modify(); else pInvis.Restore(); break;
        case 3: fNoChase = boolean; if (fNoChase) pNoChase.Modify(); else pNoChase.Restore(); break;
        case 4: flyMode = boolean; if (flyMode) { pNoFall.Modify(); Toast(env, obj, OBFUSCATE("GMod Noclip: ON!"), ToastLength::LENGTH_SHORT); } break;
        case 5: flySpeed = value; break;
        case 6: superSpeed = boolean; break;
        case 7: antiSpider = boolean; if (antiSpider) pNoSpider.Modify(); else pNoSpider.Restore(); break;
        case 8: tpItems = true; Toast(env, obj, OBFUSCATE("Предметы телепортированы!"), ToastLength::LENGTH_SHORT); break;
    }
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}
