#include <jni.h>
#include <memory>
#include "AudioEngine.h"

namespace {
std::unique_ptr<trollity::AudioEngine> g_engine;
}

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeStart(JNIEnv *, jobject) {
    if (!g_engine) {
        g_engine = std::make_unique<trollity::AudioEngine>();
    }
    return g_engine->start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeStop(JNIEnv *, jobject) {
    if (g_engine) {
        g_engine->stop();
    }
}

JNIEXPORT void JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeSetPreset(JNIEnv *, jobject, jint presetOrdinal) {
    if (g_engine) {
        g_engine->setPreset(presetOrdinal);
    }
}

JNIEXPORT void JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeSetCustomPitchSemitones(JNIEnv *, jobject, jfloat semitones) {
    if (g_engine) {
        g_engine->setCustomPitchSemitones(semitones);
    }
}

JNIEXPORT void JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeSetProcessingEnabled(JNIEnv *, jobject, jboolean enabled) {
    if (g_engine) {
        g_engine->setProcessingEnabled(enabled == JNI_TRUE);
    }
}

JNIEXPORT void JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeSetMonitoringEnabled(JNIEnv *, jobject, jboolean enabled) {
    if (g_engine) {
        g_engine->setMonitoringEnabled(enabled == JNI_TRUE);
    }
}

JNIEXPORT jdouble JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeGetLatencyMillis(JNIEnv *, jobject) {
    if (g_engine) {
        return g_engine->getLastCallbackLatencyMillis();
    }
    return 0.0;
}

JNIEXPORT jboolean JNICALL
Java_com_trollity_app_audio_NativeAudioEngine_nativeIsRunning(JNIEnv *, jobject) {
    return (g_engine && g_engine->isRunning()) ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"
