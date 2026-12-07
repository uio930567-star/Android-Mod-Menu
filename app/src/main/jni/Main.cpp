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

#define targetLibName OBFUSCATE("libil2cpp.so")

struct MemPatches {
    MemoryPatch godMode;
    MemoryPatch freezeGranny;
    MemoryPatch invisibility;
    MemoryPatch noNav;
} gPatches;

bool feature1 = false;
bool feature2 = false;
bool feature3 = false;
bool feature4 = false;

void *hack_thread(void *) {
    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    uintptr_t il2cppBase = getLibraryAddress(targetLibName);

#if defined(__aarch64__)
    // 1. Бессмертие — AIFollow.letMomSwing() -> RET
    gPatches.godMode = MemoryPatch::createWithHex(il2cppBase + 0x1451688, OBFUSCATE("C0 03 5F D6"));

    // 2. Заморозка бабки — AIFollow.Update() -> RET
    gPatches.freezeGranny = MemoryPatch::createWithHex(il2cppBase + 0x144FA30, OBFUSCATE("C0 03 5F D6"));

    // 3. Невидимость — CanSeePlayer() -> MOV W0, #0; RET
    gPatches.invisibility = MemoryPatch::createWithHex(il2cppBase + 0x144A250, OBFUSCATE("00 00 80 52 C0 03 5F D6"));

    // 4. Отключить погоню — AIFollow.newNav() -> RET
    gPatches.noNav = MemoryPatch::createWithHex(il2cppBase + 0x1451E2C, OBFUSCATE("C0 03 5F D6"));
#endif

    return nullptr;
}

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Category_GOLDEN MOD"),
            OBFUSCATE("0_Toggle_Бессмертие (God Mode)"),
            OBFUSCATE("1_Toggle_Заморозка бабки"),
            OBFUSCATE("2_Toggle_Невидимость"),
            OBFUSCATE("3_Toggle_Отключить погоню"),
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
            if (feature1) {
                if (gPatches.godMode.Modify()) {
                    Toast(env, obj, OBFUSCATE("God Mode: OK!"), ToastLength::LENGTH_SHORT);
                } else {
                    Toast(env, obj, OBFUSCATE("God Mode: FAIL!"), ToastLength::LENGTH_SHORT);
                }
            } else {
                gPatches.godMode.Restore();
            }
            break;
        case 1:
            feature2 = boolean;
            if (feature2) {
                if (gPatches.freezeGranny.Modify()) {
                    Toast(env, obj, OBFUSCATE("Freeze Granny: OK!"), ToastLength::LENGTH_SHORT);
                } else {
                    Toast(env, obj, OBFUSCATE("Freeze Granny: FAIL!"), ToastLength::LENGTH_SHORT);
                }
            } else {
                gPatches.freezeGranny.Restore();
            }
            break;
        case 2:
            feature3 = boolean;
            if (feature3) {
                gPatches.invisibility.Modify();
            } else {
                gPatches.invisibility.Restore();
            }
            break;
        case 3:
            feature4 = boolean;
            if (feature4) {
                gPatches.noNav.Modify();
            } else {
                gPatches.noNav.Restore();
            }
            break;
    }
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}
