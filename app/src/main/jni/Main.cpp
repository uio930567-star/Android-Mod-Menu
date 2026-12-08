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

struct Vector3 {
    float x, y, z;
};

struct Quaternion {
    float x, y, z, w;
};

struct MemPatches {
    MemoryPatch godMode;
    MemoryPatch freezeGranny;
    MemoryPatch invisibility;
    MemoryPatch noChase;
    MemoryPatch noFallDamage;
    MemoryPatch antiSpider;
} gPatches;

bool feature1 = false;
bool feature2 = false;
bool feature3 = false;
bool feature4 = false;
bool flyMode = false;
bool superSpeed = false;
bool antiSpider = false;
bool teleportItemsTrigger = false;
int flySpeed = 6;

std::vector<void *> itemTransforms;

void *(*Component_get_transform)(void *component);
void (*Transform_get_position_Injected)(void *nativePtr, Vector3 *ret);
void (*Transform_set_position_Injected)(void *nativePtr, Vector3 *value);
void (*Transform_get_rotation_Injected)(void *nativePtr, Quaternion *ret);

void (*old_ItemStart)(void *instance);
void hook_ItemStart(void *instance) {
    old_ItemStart(instance);
    if (instance != nullptr && Component_get_transform != nullptr) {
        void *itemTransform = Component_get_transform(instance);
        if (itemTransform != nullptr) {
            itemTransforms.push_back(itemTransform);
        }
    }
}

void (*old_FPSFixedUpdate)(void *instance);
void hook_FPSFixedUpdate(void *instance) {
    if (instance == nullptr) {
        old_FPSFixedUpdate(instance);
        return;
    }

    if (teleportItemsTrigger) {
        teleportItemsTrigger = false;
        void *thisTransform = *(void **)((uintptr_t)instance + 0x68);
        void *cameraPivot = *(void **)((uintptr_t)instance + 0x38);

        if (thisTransform != nullptr && cameraPivot != nullptr) {
            void *nativePlayer = *(void **)((uintptr_t)thisTransform + 0x10);
            void *nativeCam = *(void **)((uintptr_t)cameraPivot + 0x10);

            if (nativePlayer != nullptr && nativeCam != nullptr) {
                Vector3 playerPos = { 0.0f, 0.0f, 0.0f };
                Transform_get_position_Injected(nativePlayer, &playerPos);

                Quaternion q = { 0.0f, 0.0f, 0.0f, 1.0f };
                Transform_get_rotation_Injected(nativeCam, &q);

                float fwdX = 2.0f * (q.x * q.z + q.w * q.y);
                float fwdZ = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);

                Vector3 dropPos = {
                    playerPos.x + fwdX * 1.5f,
                    playerPos.y + 0.5f,
                    playerPos.z + fwdZ * 1.5f
                };

                for (size_t i = 0; i < itemTransforms.size(); i++) {
                    void *tr = itemTransforms[i];
                    if (tr != nullptr) {
                        void *nativeItem = *(void **)((uintptr_t)tr + 0x10);
                        if (nativeItem != nullptr) {
                            Vector3 itemPos = dropPos;
                            itemPos.y += (float)(i % 6) * 0.25f;
                            Transform_set_position_Injected(nativeItem, &itemPos);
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
        void *joystick = *(void **)((uintptr_t)instance + 0x30);
        void *cameraPivot = *(void **)((uintptr_t)instance + 0x38);
        void *thisTransform = *(void **)((uintptr_t)instance + 0x68);

        *(float *)((uintptr_t)instance + 0x84) = 0.0f;
        *(float *)((uintptr_t)instance + 0x88) = 0.0f;
        *(float *)((uintptr_t)instance + 0x8C) = 0.0f;
        *(float *)((uintptr_t)instance + 0xC0) = 0.0f;

        if (joystick != nullptr && cameraPivot != nullptr && thisTransform != nullptr) {
            void *nativePlayer = *(void **)((uintptr_t)thisTransform + 0x10);
            void *nativeCam = *(void **)((uintptr_t)cameraPivot + 0x10);

            float joyX = *(float *)((uintptr_t)joystick + 0x30);
            float joyY = *(float *)((uintptr_t)joystick + 0x34);

            if (nativePlayer != nullptr && nativeCam != nullptr && (fabsf(joyX) > 0.01f || fabsf(joyY) > 0.01f)) {
                Quaternion q = { 0.0f, 0.0f, 0.0f, 1.0f };
                Transform_get_rotation_Injected(nativeCam, &q);

                float fwdX = 2.0f * (q.x * q.z + q.w * q.y);
                float fwdY = 2.0f * (q.y * q.z - q.w * q.x);
                float fwdZ = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);

                float rightX = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
                float rightY = 2.0f * (q.x * q.y + q.w * q.z);
                float rightZ = 2.0f * (q.x * q.z - q.w * q.y);

                Vector3 pos = { 0.0f, 0.0f, 0.0f };
                Transform_get_position_Injected(nativePlayer, &pos);

                float speed = (float)(flySpeed > 0 ? flySpeed : 6) * 0.03f;

                pos.x += (fwdX * joyY + rightX * joyX) * speed;
                pos.y += (fwdY * joyY + rightY * joyX) * speed;
                pos.z += (fwdZ * joyY + rightZ * joyX) * speed;

                Transform_set_position_Injected(nativePlayer, &pos);
            }
        }
        return;
    }

    old_FPSFixedUpdate(instance);
}

void *hack_thread(void *) {
    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    uintptr_t il2cppBase = getLibraryAddress(targetLibName);

#if defined(__aarch64__)
    Component_get_transform = (void *(*)(void *))(il2cppBase + 0x2A9BEA0);
    Transform_get_position_Injected = (void (*)(void *, Vector3 *))(il2cppBase + 0x2AAAA10);
    Transform_set_position_Injected = (void (*)(void *, Vector3 *))(il2cppBase + 0x2AAAADC);
    Transform_get_rotation_Injected = (void (*)(void *, Quaternion *))(il2cppBase + 0x2AAB138);

    gPatches.godMode = MemoryPatch::createWithHex(il2cppBase + 0x145C468, OBFUSCATE("C0 03 5F D6"));
    gPatches.freezeGranny = MemoryPatch::createWithHex(il2cppBase + 0x1455230, OBFUSCATE("C0 03 5F D6"));
    gPatches.invisibility = MemoryPatch::createWithHex(il2cppBase + 0x14D8C8C, OBFUSCATE("C0 03 5F D6"));
    gPatches.noChase = MemoryPatch::createWithHex(il2cppBase + 0x145C4FC, OBFUSCATE("C0 03 5F D6"));

    gPatches.noFallDamage = MemoryPatch::createWithHex(il2cppBase + 0x14E756C, OBFUSCATE("C0 03 5F D6"));
    gPatches.antiSpider = MemoryPatch::createWithHex(il2cppBase + 0x14E7C60, OBFUSCATE("C0 03 5F D6"));

    DobbyHook((void *)(il2cppBase + 0x14E5034), (void *)hook_FPSFixedUpdate, (void **)&old_FPSFixedUpdate);
    DobbyHook((void *)(il2cppBase + 0x1524A38), (void *)hook_ItemStart, (void **)&old_ItemStart);
#endif

    return nullptr;
}

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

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

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj,
             jint featNum, jstring featName, jint value, jlong Lvalue,
             jboolean boolean, jstring str) {

    switch (featNum) {
        case 0:
            feature1 = boolean;
            if (feature1) gPatches.godMode.Modify();
            else gPatches.godMode.Restore();
            break;
        case 1:
            feature2 = boolean;
            if (feature2) gPatches.freezeGranny.Modify();
            else gPatches.freezeGranny.Restore();
            break;
        case 2:
            feature3 = boolean;
            if (feature3) gPatches.invisibility.Modify();
            else gPatches.invisibility.Restore();
            break;
        case 3:
            feature4 = boolean;
            if (feature4) gPatches.noChase.Modify();
            else gPatches.noChase.Restore();
            break;
        case 4:
            flyMode = boolean;
            if (flyMode) {
                gPatches.noFallDamage.Modify();
                Toast(env, obj, OBFUSCATE("GMod Noclip: ON!"), ToastLength::LENGTH_SHORT);
            }
            break;
        case 5:
            flySpeed = value;
            break;
        case 6:
            superSpeed = boolean;
            break;
        case 7:
            antiSpider = boolean;
            if (antiSpider) gPatches.antiSpider.Modify();
            else gPatches.antiSpider.Restore();
            break;
        case 8:
            teleportItemsTrigger = true;
            Toast(env, obj, OBFUSCATE("Предметы телепортированы!"), ToastLength::LENGTH_SHORT);
            break;
    }
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}
