#include "webm.h"
#include <jni.h>
#include <android/bitmap.h>
#include <atomic>
#include <memory>
#include <mutex>
#include <unordered_map>
namespace {
std::mutex gate;
std::unordered_map<jlong, std::shared_ptr<stardroid::remastered::WebmMovie>> movies;
jlong serial = 1;
void failure(JNIEnv* env, const char* message) { env->ThrowNew(env->FindClass("java/lang/IllegalArgumentException"), message); }
std::shared_ptr<stardroid::remastered::WebmMovie> movie(jlong id) {
    std::lock_guard<std::mutex> lock(gate);
    auto found = movies.find(id);
    if (found == movies.end()) throw std::runtime_error("Closed WebM movie");
    return found->second;
}
}
extern "C" JNIEXPORT jlong JNICALL Java_org_openbw_androidtest_Hd2Movie_nativeOpen(JNIEnv* env, jclass, jstring path) {
    if (!path) { failure(env, "Missing WebM path"); return 0; }
    const char* chars = env->GetStringUTFChars(path, nullptr);
    if (!chars) return 0;
    std::string value(chars); env->ReleaseStringUTFChars(path, chars);
    try {
        auto opened = std::make_shared<stardroid::remastered::WebmMovie>(value);
        std::lock_guard<std::mutex> lock(gate);
        if (movies.size() >= 8) throw std::runtime_error("Too many WebM decoders");
        jlong id = serial++; movies.emplace(id, std::move(opened)); return id;
    } catch (const std::exception& error) { failure(env, error.what()); return 0; }
}
extern "C" JNIEXPORT jintArray JNICALL Java_org_openbw_androidtest_Hd2Movie_nativeInfo(JNIEnv* env, jclass, jlong id) {
    try {
        auto m = movie(id);
        auto info = m->scheduling_metadata();
        jintArray out = env->NewIntArray(jsize(info.size()));
        if (out) env->SetIntArrayRegion(out, 0, jsize(info.size()), info.data());
        return out;
    } catch (const std::exception& error) { failure(env, error.what()); return nullptr; }
}
extern "C" JNIEXPORT void JNICALL Java_org_openbw_androidtest_Hd2Movie_nativeFrame(JNIEnv* env, jclass, jlong id, jlong time, jobject bitmap) {
    void* pixels = nullptr;
    try {
        auto m = movie(id); AndroidBitmapInfo info{};
        if (!bitmap || AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS
            || info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 || !info.width || !info.height
            || uint64_t(info.width) * info.height > 1024 * 1024
            || AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS)
            throw std::runtime_error("Invalid WebM bitmap");
        m->frame(time, static_cast<uint32_t*>(pixels), info.width, info.height, info.stride / 4, true);
        AndroidBitmap_unlockPixels(env, bitmap); pixels = nullptr;
    } catch (const std::exception& error) {
        if (pixels) AndroidBitmap_unlockPixels(env, bitmap);
        failure(env, error.what());
    }
}
extern "C" JNIEXPORT void JNICALL Java_org_openbw_androidtest_Hd2Movie_nativeClose(JNIEnv*, jclass, jlong id) {
    std::lock_guard<std::mutex> lock(gate); movies.erase(id);
}
