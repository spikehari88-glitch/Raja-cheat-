// cpp | jni_bridge.cpp | C++17 | target: JNI bridge Kotlin ↔ native
#include <jni.h>
#include <string>
#include <vector>
#include <memory>
#include "aim_core.h"
#include "detector.h"

static std::unique_ptr<AimCore> g_engine;
static std::unique_ptr<Detector> g_detector;

extern "C" {

JNIEXPORT void JNICALL
Java_com_ffwebagent_AimNative_initEngine(JNIEnv*, jobject, jint w, jint h) {
    g_engine = std::make_unique<AimCore>(w, h);
}

JNIEXPORT void JNICALL
Java_com_ffwebagent_AimNative_initDetector(JNIEnv* env, jobject,
                                           jstring model_path, jint input_size) {
    const char* path = env->GetStringUTFChars(model_path, nullptr);
    g_detector = std::make_unique<Detector>(std::string(path), input_size);
    env->ReleaseStringUTFChars(model_path, path);
}

// input: intArray [cx, cy, conf] × N
// return: index target terpilih, -1 kalau gak ada
JNIEXPORT jint JNICALL
Java_com_ffwebagent_AimNative_pickTarget(JNIEnv* env, jobject,
                                         jintArray jtargets, jfloat fov,
                                         jfloat cx, jfloat cy) {
    if (!g_engine || !jtargets) return -1;

    jsize len = env->GetArrayLength(jtargets);
    jint* arr = env->GetIntArrayElements(jtargets, nullptr);

    std::vector<Target> targets;
    targets.reserve(len / 3);
    for (int i = 0; i + 2 < len; i += 3) {
        targets.push_back({
            static_cast<float>(arr[i]),
            static_cast<float>(arr[i + 1]),
            static_cast<float>(arr[i + 2]) / 1000.0f  // conf di-encode ×1000
        });
    }
    env->ReleaseIntArrayElements(jtargets, arr, JNI_ABORT);

    return g_engine->pick_target(targets, fov, cx, cy);
}

// return: floatArray [dx, dy]
JNIEXPORT jfloatArray JNICALL
Java_com_ffwebagent_AimNative_computeDrag(JNIEnv* env, jobject,
                                          jfloat tx, jfloat ty,
                                          jfloat smoothing,
                                          jfloat cx, jfloat cy) {
    jfloatArray out = env->NewFloatArray(2);
    if (!g_engine) return out;

    Target t{tx, ty, 1.0f};
    Delta d = g_engine->compute_drag(t, smoothing, cx, cy);
    jfloat buf[2] = {d.dx, d.dy};
    env->SetFloatArrayRegion(out, 0, 2, buf);
    return out;
}

// input: ByteArray RGBA8888, width, height
// return: intArray [cx, cy, conf×1000] × N
JNIEXPORT jintArray JNICALL
Java_com_ffwebagent_AimNative_detect(JNIEnv* env, jobject,
                                     jbyteArray jrgba, jint width, jint height) {
    if (!g_detector || !g_detector->ok() || !jrgba) {
        return env->NewIntArray(0);
    }

    jsize len = env->GetArrayLength(jrgba);
    jbyte* bytes = env->GetByteArrayElements(jrgba, nullptr);

    auto targets = g_detector->detect(
        reinterpret_cast<const uint8_t*>(bytes), width, height
    );

    env->ReleaseByteArrayElements(jrgba, bytes, JNI_ABORT);

    std::vector<jint> flat;
    flat.reserve(targets.size() * 3);
    for (const auto& t : targets) {
        flat.push_back(static_cast<jint>(t.cx));
        flat.push_back(static_cast<jint>(t.cy));
        flat.push_back(static_cast<jint>(t.confidence * 1000.0f));
    }

    jintArray out = env->NewIntArray(flat.size());
    env->SetIntArrayRegion(out, 0, flat.size(), flat.data());
    return out;
}

} // extern "C"
