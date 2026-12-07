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
    LOGI(OBFUSCATE("pthread created"));

    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    LOGI(OBFUSCATE("%s has been loaded"), (const char *) targetLibName);

#if defined(__aarch64__)
    // 1. Бессмертие — AIFollow.letMomSwing() -> RET
    gPatches.godMode = MemoryPatch::createWithHex((uintptr_t) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1451688")), OBFUSCATE("C0 03 5F D6"));

    // 2. Заморозка бабки — AIFollow.Update() -> RET
    gPatches.freezeGranny = MemoryPatch::createWithHex((uintptr_t) getAbsoluteAddress(targetLibName, OBFUSCATE("0x144FA30")), OBFUSCATE("C0 03 5F D6"));

    // 3. Невидимость — CanSeePlayer() -> MOV W0, #0; RET
    gPatches.invisibility = MemoryPatch::createWithHex((uintptr_t) getAbsoluteAddress(targetLibName, OBFUSCATE("0x144A250")), OBFUSCATE("00 00 80 52 C0 03 5F D6"));

    // 4. Отключить погоню — AIFollow.newNav() -> RET
    gPatches.noNav = MemoryPatch::createWithHex((uintptr_t) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1451E2C")), OBFUSCATE("C0 03 5F D6"));
#endif

    LOGI(OBFUSCATE("Done"));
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
                gPatches.godMode.Modify();
            } else {
                gPatches.godMode.Restore();
            }
            break;
        case 1:
            feature2 = boolean;
            if (feature2) {
                gPatches.freezeGranny.Modify();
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

void Init(JNIEnv *env, jobject thiz, jobject ctx, jobject title, jobject subtitle) {
    setText(env, title, OBFUSCATE("<b>GOLDEN MOD</b>"));
    setText(env, subtitle, OBFUSCATE("<b>Granny v1.8.13</b>"));

    Toast(env, ctx, OBFUSCATE("GOLDEN MOD LOADED"), ToastLength::LENGTH_LONG);
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"),            OBFUSCATE("()Ljava/lang/String;"),                                                           reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"), OBFUSCATE("()Ljava/lang/String;"),                                                           reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("IsGameLibLoaded"), OBFUSCATE("()Z"),                                                                            reinterpret_cast<void *>(isGameLibLoaded)},
            {OBFUSCATE("Init"),            OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"),    OBFUSCATE("()[Ljava/lang/String;"),                                                          reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"),  OBFUSCATE("()[Ljava/lang/String;"),                                                          reinterpret_cast<void *>(GetFeatureList)},
    };

    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IJZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"), reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

extern "C"
JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    vm->GetEnv((void **) &env, JNI_VERSION_1_6);
    if (RegisterMenu(env) != 0)
        return JNI_ERR;
    if (RegisterPreferences(env) != 0)
        return JNI_ERR;
    if (RegisterMain(env) != 0)
        return JNI_ERR;
    return JNI_VERSION_1_6;
}

__attribute__((constructor))
void lib_main() {
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}
