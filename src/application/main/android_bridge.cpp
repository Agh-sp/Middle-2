#if defined(__ANDROID__)
#include "application/main/android_bridge.h"

#include <SDL_system.h>
#include <jni.h>

namespace {
JavaVM* g_vm = nullptr;

class scoped_env {
public:
    scoped_env() {
        auto* current = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
        if (current) { env_ = current; return; }
        if (g_vm && g_vm->AttachCurrentThread(&env_, nullptr) == JNI_OK) attached_ = g_vm;
    }
    ~scoped_env() { if (attached_) attached_->DetachCurrentThread(); }
    JNIEnv* get() const { return env_; }
private:
    JNIEnv* env_ = nullptr;
    JavaVM* attached_ = nullptr;
};

jclass main_activity_class(JNIEnv* env) {
    auto activity = static_cast<jobject>(SDL_AndroidGetActivity());
    if (!activity) return nullptr;
    auto result = env->GetObjectClass(activity);
    env->DeleteLocalRef(activity);
    return result;
}

jstring to_java(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

std::string from_java(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    if (!chars) return {};
    std::string result(chars);
    env->ReleaseStringUTFChars(value, chars);
    return result;
}

std::string call_string_method(const char* name, const char* signature, const std::string& a = {}, const std::string& b = {}, const std::string& c = {}, const std::string& d = {}) {
    scoped_env scoped;
    auto* env = scoped.get();
    if (!env) return {};
    auto cls = main_activity_class(env);
    if (!cls) return {};
    auto method = env->GetStaticMethodID(cls, name, signature);
    if (!method) { env->ExceptionClear(); env->DeleteLocalRef(cls); return {}; }
    auto ja = to_java(env, a), jb = to_java(env, b), jc = to_java(env, c), jd = to_java(env, d);
    auto result = static_cast<jstring>(env->CallStaticObjectMethod(cls, method, ja, jb, jc, jd));
    if (env->ExceptionCheck()) { env->ExceptionClear(); }
    auto text = from_java(env, result);
    if (result) env->DeleteLocalRef(result);
    env->DeleteLocalRef(ja); env->DeleteLocalRef(jb); env->DeleteLocalRef(jc); env->DeleteLocalRef(jd); env->DeleteLocalRef(cls);
    return text;
}

bool call_boolean_method(const char* name, const char* signature, const std::string& value) {
    scoped_env scoped;
    auto* env = scoped.get();
    if (!env) return false;
    auto cls = main_activity_class(env);
    if (!cls) return false;
    auto method = env->GetStaticMethodID(cls, name, signature);
    if (!method) { env->ExceptionClear(); env->DeleteLocalRef(cls); return false; }
    auto arg = to_java(env, value);
    const auto result = env->CallStaticBooleanMethod(cls, method, arg) == JNI_TRUE;
    if (env->ExceptionCheck()) { env->ExceptionClear(); }
    env->DeleteLocalRef(arg); env->DeleteLocalRef(cls);
    return result;
}

bool call_boolean_method_no_args(const char* name, const char* signature) {
    scoped_env scoped;
    auto* env = scoped.get();
    if (!env) return false;
    auto cls = main_activity_class(env);
    if (!cls) return false;
    auto method = env->GetStaticMethodID(cls, name, signature);
    if (!method) { env->ExceptionClear(); env->DeleteLocalRef(cls); return false; }
    const auto result = env->CallStaticBooleanMethod(cls, method) == JNI_TRUE;
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls);
    return result;
}
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    g_vm = vm;
    return JNI_VERSION_1_6;
}

namespace android_bridge {
std::string http_request(const std::string& method, const std::string& url, const std::string& json_body, const std::string& bearer_token) {
    return call_string_method("httpRequest", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", method, url, json_body, bearer_token);
}
std::string load_session_json() {
    scoped_env scoped;
    auto* env = scoped.get();
    if (!env) return {};
    auto cls = main_activity_class(env);
    if (!cls) return {};
    auto method = env->GetStaticMethodID(cls, "loadSessionJson", "()Ljava/lang/String;");
    if (!method) { env->ExceptionClear(); env->DeleteLocalRef(cls); return {}; }
    auto result = static_cast<jstring>(env->CallStaticObjectMethod(cls, method));
    if (env->ExceptionCheck()) env->ExceptionClear();
    auto text = from_java(env, result);
    if (result) env->DeleteLocalRef(result);
    env->DeleteLocalRef(cls);
    return text;
}
bool save_session_json(const std::string& json) { return call_boolean_method("saveSessionJson", "(Ljava/lang/String;)Z", json); }
bool clear_session_json() { return call_boolean_method_no_args("clearSessionJson", "()Z"); }
bool open_registration_url() { return call_boolean_method_no_args("openRegistrationUrl", "()Z"); }
}
#endif
