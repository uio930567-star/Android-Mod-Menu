#include <list>
#include <vector>
#include <cstring>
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
int flyVertical = 0;

void (*old_FPSFixedUpdate)(void *instance);
void hook_FPSFixedUpdate(void *instance) {
    if (instance != nullptr) {
        if (superSpeed) {
            *(float *)((uintptr_t)instance + 0x40) = 14.0f; // forwardSpeed
            *(float *)((uintptr_t)instance + 0x44) = 12.0f; // backwardSpeed
            *(float *)((uintptr_t)instance + 0x48) = 12.0f; // sidestepSpeed
        }
        if (flyMode) {
            *(float *)((uintptr_t)instance + 0x50) = 1.0f; // inAirMultiplier (руление в воздухе)
            *(float *)((uintptr_t)instance + 0xC0) = 0.0f; // timeInAir = 0 (не засчитывает падение)
        }
    }

    old_FPSFixedUpdate(instance);

    if (instance != nullptr && flyMode) {
        // Перезаписываем вертикальную скорость velocity.y ПОСЛЕ расчёта гравитации
        *(float *)((uintptr_t)instance + 0x88) = (float)flyVertical;
        *(float *)((uintptr_t)instance + 0xC0) = 0.0f;
    }
}

void *hack_thread(void *) {
    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    uintptr_t il2cppBase = getLibraryAddress(targetLibName);

#if defined(__aarch64__)
    // Старые проверенные патчи
    gPatches.godMode = MemoryPatch::createWithHex(il2cppBase + 0x145C468, OBFUSCATE("C0 03 5F D6"));
    gPatches.freezeGranny = MemoryPatch::createWithHex(il2cppBase + 0x1455230, OBFUSCATE("C0 03 5F D6"));
    gPatches.invisibility = MemoryPatch::createWithHex(il2cppBase + 0x14D8C8C, OBFUSCATE("C0 03 5F D6"));
    gPatches.noChase = MemoryPatch::createWithHex(il2cppBase + 0x145C4FC, OBFUSCATE("C0 03 5F D6"));

    // Защита от падения с высоты — FPSControllerNEW.PlayerLandBad()
    gPatches.noFallDamage = MemoryPatch::createWithHex(il2cppBase + 0x14E756C, OBFUSCATE("C0 03 5F D6"));

    // Анти-паук — FPSControllerNEW.PlayerGetsCaughtSpider()
    gPatches.antiSpider = MemoryPatch::createWithHex(il2cppBase + 0x14E7C60, OBFUSCATE("C0 03 5F D6"));

    // Хук на FPSControllerNEW.FixedUpdate() для полёта и супер-скорости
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
            OBFUSCATE("4_Toggle_Полёт по карте (Fly)"),
            OBFUSCATE("5_SeekBar_Высота полёта (Вниз / Стоп / Вверх)_-10_10"),
            OBFUSCATE("6_Toggle_Супер-скорость (x3)"),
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
                Toast(env, obj, OBFUSCATE("Fly Mode: ON!"), ToastLength::LENGTH_SHORT);
            } else {
                flyVertical = 0;
            }
            break;
        case 5:
            flyVertical = value;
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
