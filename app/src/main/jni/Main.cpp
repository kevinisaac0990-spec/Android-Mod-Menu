#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <string>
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
#include "dobby.h"

// Silksong (Unity 6000.3.10f1) - menu simple. SIN PROBAR.
// Direccion usada (de TU libil2cpp.so): PlayerData.AddSilk(int) = 0x29309D4
// Campos de PlayerData: health 0x60, maxHealth 0x64, geo 0x80,
// silk 0x84, silkMax 0x88, isInvincible 0x283

bool vidaInfinita = false, sedaInfinita = false;
bool invencible = false, rosariosMax = false;
int rosariosValor = 99999;
void *playerData = nullptr;

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;
    const char *features[] = {
            OBFUSCATE("Toggle_Vida infinita"),
            OBFUSCATE("Toggle_Seda infinita"),
            OBFUSCATE("Toggle_Invencible"),
            OBFUSCATE("Toggle_Rosarios al maximo"),
            OBFUSCATE("SeekBar_Cantidad de rosarios_1_99999"),
    };
    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray) env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")), env->NewStringUTF(""));
    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));
    return (ret);
}

#define targetLibName OBFUSCATE("libil2cpp.so")

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value, jlong Lvalue, jboolean boolean, jstring text) {
    switch (featNum) {
        case 0: vidaInfinita = boolean; break;
        case 1: sedaInfinita = boolean; break;
        case 2: invencible = boolean; break;
        case 3: rosariosMax = boolean; break;
        case 4: rosariosValor = value; break;
        default: break;
    }
}

// Solo sirve para capturar el objeto PlayerData del jugador
bool (*old_AddSilk)(void *instance, int amount);
bool AddSilk(void *instance, int amount) {
    if (instance != nullptr) playerData = instance;
    return old_AddSilk(instance, amount);
}

void hack_thread() {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }
    sleep(5);
#if defined(__aarch64__)
    HOOK(targetLibName, "0x29309D4", AddSilk, old_AddSilk);
#endif
    LOGI(OBFUSCATE("Hook listo"));

    while (true) {
        usleep(100000);
        if (playerData == nullptr) continue;
        char *p = (char *) playerData;
        if (vidaInfinita) {
            int m = *(int *) (p + 0x64);
            if (m > 0 && m < 100) *(int *) (p + 0x60) = m;
        }
        if (sedaInfinita) {
            int m = *(int *) (p + 0x88);
            if (m > 0 && m < 100) *(int *) (p + 0x84) = m;
        }
        if (invencible) *(bool *) (p + 0x283) = true;
        if (rosariosMax) *(int *) (p + 0x80) = rosariosValor;
    }
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread).detach();
}
