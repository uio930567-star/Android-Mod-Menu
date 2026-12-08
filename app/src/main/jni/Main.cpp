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
int flySpeed = 5;

void (*Transform_get_position_Injected)(void *nativePtr, Vector3 *ret);
void (*Transform_set_position_Injected)(void *nativePtr, Vector3 *value);
void (*Transform_get_rotation_Injected)(void *nativePtr, Quaternion *ret);

void (*old_FPSFixedUpdate)(void *instance);
void hook_FPSFixedUpdate(void *instance) {
    if (instance != nullptr) {
        if (superSpeed && !flyMode) {
            *(float *)((uintptr_t)instance + 0x40) = 14.0f; // forwardSpeed
            *(float *)((uintptr_t)instance + 0x44) = 12.0f; // backwardSpeed
            *(float *)((uintptr_t)instance + 0x48) = 12.0f; // sidestepSpeed
        }

        if (flyMode) {
            void *joystick = *(void **)((uintptr_t)instance + 0x30);
            void *cameraPivot = *(void **)((uintptr_t)instance + 0x38);
            void *thisTransform = *(void **)((uintptr_t)instance + 0x68);

            // Обнуляем гравитацию, инерцию и таймер падения
            *(float *)((uintptr_t)instance + 0x84) = 0.0f;
            *(float *)((uintptr_t)instance + 0x88) = 0.0f;
            *(float *)((uintptr_t)instance + 0x8C) = 0.0f;
            *(float *)((uintptr_t)instance + 0xC0) = 0.0f;

            if (joystick != nullptr && cameraPivot != nullptr && thisTransform != nullptr) {
                void *nativePlayer = *(void **)((uintptr_t)thisTransform + 0x10);
                void *nativeCam = *(void **)((uintptr_t)cameraPivot + 0x10);

                float joyX = *(float *)((uintptr_t)joystick + 0x30);
                float joyY = *(float *)((uintptr_t)joystick + 0x34);

                if (nativePlayer != nullptr && nativeCam != nullptr && (joyX != 0.0f || joyY != 0.0f)) {
                    Quaternion q = { 0.0f, 0.0f, 0.0f, 1.0f };
                    Transform_get_rotation_Injected(nativeCam, &q);

                    // Направление взгляда камеры (Forward) в 3D (вперёд + вверх/вниз)
                    float fwdX = 2.0f * (q.x * q.z + q.w * q.y);
                    float fwdY = 2.0f * (q.y * q.z - q.w * q.x);
                    float fwdZ = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);

                    // Направление вправо от камеры (Right) для стрейфа
                    float rightX = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
                    float rightY = 2.0f * (q.x * q.y + q.w * q.z);
                    float rightZ = 2.0f * (q.x * q.z - q.w * q.y);

                    Vector3 currentPos = { 0.0f, 0.0f, 0.0f };
                    Transform_get_position_Injected(nativePlayer, &currentPos);

                    float speed = (float)(flySpeed > 0 ? flySpeed : 5) * 0.035f;
                    currentPos.x += (fwdX * joyY + rightX * joyX) * speed;
                    currentPos.y += (fwdY * joyY + rightY * joyX) * speed;
                    currentPos.z += (fwdZ * joyY + rightZ * joyX) * speed;

                    Transform_set_position_Injected(nativePlayer, &currentPos);
                }
            }
            return; // Пропускаем CharacterController и стены — полный Noclip сквозь всё!
        }
    }

    old_FPSFixedUpdate(instance);
}

void *hack_thread(void *) {
    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    uintptr_t il2cppBase = getLibraryAddress(targetLibName);

#if defined(__aarch64__)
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
            OBFUSCATE("Category_ПЕРЕДВИЖЕНИЕ И ПОЛЁТ"),
            OBFUSCATE("4_Toggle_Полёт сквозь стены (Noclip)"),
            OBFUSCATE("5_SeekBar_Скорость полёта_1_15"),
            OBFUSCATE("6_Toggle_Супер-скорость бега (x3)"),
            OBFUSCATE("7_Toggle_Анти-паук (Подвал)"),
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
                Toast(env, obj, OBFUSCATE("Noclip Fly: ON!"), ToastLength::LENGTH_SHORT);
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
    }
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}
