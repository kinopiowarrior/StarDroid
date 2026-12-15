#include "rar_extract.h"
#include <jni.h>
#include <codecvt>
#include <locale>
#include <stdexcept>
namespace {
std::string string(JNIEnv* env, jstring text) {
    if (!text) throw std::runtime_error("Missing RAR path.");
    const jchar* value = env->GetStringChars(text, nullptr);
    if (!value) throw std::runtime_error("Cannot read RAR path.");
    std::u16string utf16(reinterpret_cast<const char16_t*>(value), env->GetStringLength(text));
    env->ReleaseStringChars(text, value);
    if (utf16.find(u'\0') != std::u16string::npos) throw std::runtime_error("RAR path contains a null character.");
    return std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(utf16);
}
jstring string(JNIEnv* env, const std::string& text) {
    auto utf16 = std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().from_bytes(text);
    return env->NewString(reinterpret_cast<const jchar*>(utf16.data()), jsize(utf16.size()));
}
void failure(JNIEnv* env, const char* message) {
    if (!env->ExceptionCheck()) env->ThrowNew(env->FindClass("java/io/IOException"), message);
}
}
extern "C" JNIEXPORT jint JNICALL Java_org_openbw_androidtest_NativeArchive_extract(
        JNIEnv* env, jclass, jobjectArray input, jstring output, jlong max_expanded,
        jlong max_file, jint max_entries, jobject callback) {
    try {
        if (!input || !callback || max_expanded <= 0 || max_file <= 0 || max_entries <= 0)
            throw std::runtime_error("Missing RAR input, callback, or import limit.");
        jsize count = env->GetArrayLength(input);
        if (!count || count > 4096) throw std::runtime_error("Select a complete RAR archive with at most 4096 parts.");
        std::vector<std::string> paths;
        for (jsize i = 0; i < count; ++i) {
            auto item = static_cast<jstring>(env->GetObjectArrayElement(input, i));
            paths.emplace_back(string(env, item)); env->DeleteLocalRef(item);
        }
        std::string target = string(env, output);
        jclass klass = env->GetObjectClass(callback);
        jmethodID accept = env->GetMethodID(klass, "accept", "(Ljava/lang/String;J)Z");
        jmethodID progress = env->GetMethodID(klass, "progress", "(JJ)Z");
        env->DeleteLocalRef(klass);
        if (!accept || !progress || env->ExceptionCheck()) return 0;
        stardroid::archive::Callbacks calls;
        calls.accept = [&](const std::string& name, uint64_t size) {
            jstring path = string(env, name);
            if (!path) throw std::runtime_error("Cannot deliver RAR file name.");
            jboolean accepted = env->CallBooleanMethod(callback, accept, path, jlong(size));
            env->DeleteLocalRef(path);
            if (env->ExceptionCheck()) throw std::runtime_error("RAR import callback failed.");
            return accepted == JNI_TRUE;
        };
        calls.progress = [&](uint64_t done, int64_t total) {
            if (env->ExceptionCheck()) return false;
            jboolean proceed = env->CallBooleanMethod(callback, progress, jlong(done), jlong(total));
            if (env->ExceptionCheck()) throw std::runtime_error("RAR import callback failed.");
            return proceed == JNI_TRUE;
        };
        stardroid::archive::Limits limits{uint64_t(max_expanded), uint64_t(max_file), size_t(max_entries)};
        auto result = stardroid::archive::extract_rar(paths, target, limits, calls);
        if (!result.success) { failure(env, result.error.c_str()); return 0; }
        return jint(result.files);
    } catch (const std::exception& error) { failure(env, error.what()); return 0; }
    catch (...) { failure(env, "Could not read this RAR archive."); return 0; }
}
