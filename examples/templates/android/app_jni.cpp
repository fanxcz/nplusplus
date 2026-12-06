#include <jni.h>
#include <android/log.h>

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace {
constexpr const char* kTag = "NppMobile";
JavaVM* g_vm = nullptr;
jobject g_activity = nullptr;
jmethodID g_set_title = nullptr;
jmethodID g_set_background = nullptr;
jmethodID g_add_text = nullptr;
jmethodID g_add_button = nullptr;
jmethodID g_add_input = nullptr;
jmethodID g_set_text = nullptr;
std::mutex g_state_mutex;

JNIEnv* current_env(bool& should_detach) {
    should_detach = false;
    if (!g_vm)
        return nullptr;

    JNIEnv* env = nullptr;
    const jint state = g_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
    if (state == JNI_OK)
        return env;
    if (state != JNI_EDETACHED)
        return nullptr;
    if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK)
        return nullptr;
    should_detach = true;
    return env;
}

bool is_continuation(unsigned char value) {
    return (value & 0xc0u) == 0x80u;
}

std::string from_java_string(JNIEnv* env, jstring input) {
    if (!input)
        return {};

    const jsize length = env->GetStringLength(input);
    const jchar* chars = env->GetStringChars(input, nullptr);
    if (!chars)
        return {};

    std::string utf8;
    utf8.reserve(static_cast<std::size_t>(length) * 3u);
    const auto append_codepoint = [&utf8](std::uint32_t cp) {
        if (cp <= 0x7fu) {
            utf8.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7ffu) {
            utf8.push_back(static_cast<char>(0xc0u | (cp >> 6)));
            utf8.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else if (cp <= 0xffffu) {
            utf8.push_back(static_cast<char>(0xe0u | (cp >> 12)));
            utf8.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3fu)));
            utf8.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        } else {
            utf8.push_back(static_cast<char>(0xf0u | (cp >> 18)));
            utf8.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3fu)));
            utf8.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3fu)));
            utf8.push_back(static_cast<char>(0x80u | (cp & 0x3fu)));
        }
    };

    for (jsize i = 0; i < length; ++i) {
        std::uint32_t cp = chars[i];
        if (cp >= 0xd800u && cp <= 0xdbffu && i + 1 < length &&
            chars[i + 1] >= 0xdc00u && chars[i + 1] <= 0xdfffu) {
            cp = 0x10000u + ((cp - 0xd800u) << 10) +
                 (static_cast<std::uint32_t>(chars[++i]) - 0xdc00u);
        } else if (cp >= 0xd800u && cp <= 0xdfffu) {
            cp = 0xfffdu;
        }
        append_codepoint(cp);
    }

    env->ReleaseStringChars(input, chars);
    return utf8;
}

jstring to_java_string(JNIEnv* env, const char* input) {
    const auto* cursor = reinterpret_cast<const unsigned char*>(input ? input : "");
    std::vector<jchar> utf16;
    while (*cursor) {
        std::uint32_t codepoint = 0xfffdu;
        std::size_t length = 1;
        const unsigned char a = cursor[0];

        if (a < 0x80u) {
            codepoint = a;
        } else if ((a & 0xe0u) == 0xc0u && cursor[1] && is_continuation(cursor[1])) {
            const std::uint32_t cp =
                (static_cast<std::uint32_t>(a & 0x1fu) << 6) |
                static_cast<std::uint32_t>(cursor[1] & 0x3fu);
            if (cp >= 0x80u) {
                codepoint = cp;
                length = 2;
            }
        } else if ((a & 0xf0u) == 0xe0u && cursor[1] && cursor[2] &&
                   is_continuation(cursor[1]) && is_continuation(cursor[2])) {
            const std::uint32_t cp =
                (static_cast<std::uint32_t>(a & 0x0fu) << 12) |
                (static_cast<std::uint32_t>(cursor[1] & 0x3fu) << 6) |
                static_cast<std::uint32_t>(cursor[2] & 0x3fu);
            if (cp >= 0x800u && !(cp >= 0xd800u && cp <= 0xdfffu)) {
                codepoint = cp;
                length = 3;
            }
        } else if ((a & 0xf8u) == 0xf0u && cursor[1] && cursor[2] && cursor[3] &&
                   is_continuation(cursor[1]) && is_continuation(cursor[2]) &&
                   is_continuation(cursor[3])) {
            const std::uint32_t cp =
                (static_cast<std::uint32_t>(a & 0x07u) << 18) |
                (static_cast<std::uint32_t>(cursor[1] & 0x3fu) << 12) |
                (static_cast<std::uint32_t>(cursor[2] & 0x3fu) << 6) |
                static_cast<std::uint32_t>(cursor[3] & 0x3fu);
            if (cp >= 0x10000u && cp <= 0x10ffffu) {
                codepoint = cp;
                length = 4;
            }
        }

        if (codepoint <= 0xffffu) {
            utf16.push_back(static_cast<jchar>(codepoint));
        } else {
            codepoint -= 0x10000u;
            utf16.push_back(static_cast<jchar>(0xd800u + (codepoint >> 10)));
            utf16.push_back(static_cast<jchar>(0xdc00u + (codepoint & 0x3ffu)));
        }
        cursor += length;
    }

    const jchar empty = 0;
    return env->NewString(utf16.empty() ? &empty : utf16.data(),
                          static_cast<jsize>(utf16.size()));
}

void report_and_clear_exception(JNIEnv* env, const char* operation) {
    if (env->ExceptionCheck()) {
        __android_log_print(ANDROID_LOG_ERROR, kTag, "Java exception during %s", operation);
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
}

jmethodID method_for_slot(int slot) {
    switch (slot) {
    case 0: return g_set_title;
    case 1: return g_add_text;
    case 2: return g_add_button;
    case 3: return g_set_text;
    case 4: return g_add_input;
    default: return nullptr;
    }
}

void call_string(int slot, const char* value) {
    bool detach = false;
    JNIEnv* env = current_env(detach);
    if (!env)
        return;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        const jmethodID method = method_for_slot(slot);
        if (g_activity && method) {
            jstring text = to_java_string(env, value);
            if (text) {
                env->CallVoidMethod(g_activity, method, text);
                report_and_clear_exception(env, "string UI call");
                env->DeleteLocalRef(text);
            }
        }
    }
    if (detach)
        g_vm->DetachCurrentThread();
}

void call_id_string(int slot, std::int64_t id, const char* value) {
    bool detach = false;
    JNIEnv* env = current_env(detach);
    if (!env)
        return;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        const jmethodID method = method_for_slot(slot);
        if (g_activity && method) {
            jstring text = to_java_string(env, value);
            if (text) {
                env->CallVoidMethod(g_activity, method, static_cast<jlong>(id), text);
                report_and_clear_exception(env, "view UI call");
                env->DeleteLocalRef(text);
            }
        }
    }
    if (detach)
        g_vm->DetachCurrentThread();
}
} // namespace

extern "C" std::int64_t npp_mobile_app_entry() __asm__("main");
extern "C" char* npp_str_concat(const char* a, const char* b);
extern "C" void mobile_on_click(std::int64_t) __attribute__((weak));
extern "C" void mobile_on_text_changed(std::int64_t, const char*) __attribute__((weak));
extern "C" void mobile_on_pause() __attribute__((weak));
extern "C" void mobile_on_resume() __attribute__((weak));

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    g_vm = vm;
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativeStart(JNIEnv* env, jobject activity) {
    jclass activity_class = env->GetObjectClass(activity);
    if (!activity_class)
        return;

    const jmethodID set_title =
        env->GetMethodID(activity_class, "uiSetTitle", "(Ljava/lang/String;)V");
    const jmethodID set_background =
        env->GetMethodID(activity_class, "uiSetBackground", "(JJJ)V");
    const jmethodID add_text =
        env->GetMethodID(activity_class, "uiAddText", "(JLjava/lang/String;)V");
    const jmethodID add_button =
        env->GetMethodID(activity_class, "uiAddButton", "(JLjava/lang/String;)V");
    const jmethodID add_input =
        env->GetMethodID(activity_class, "uiAddInput", "(JLjava/lang/String;)V");
    const jmethodID set_text =
        env->GetMethodID(activity_class, "uiSetText", "(JLjava/lang/String;)V");
    env->DeleteLocalRef(activity_class);

    if (!set_title || !set_background || !add_text || !add_button || !add_input || !set_text) {
        report_and_clear_exception(env, "looking up Android UI methods");
        __android_log_print(ANDROID_LOG_ERROR, kTag,
                            "Android Activity is missing an N++ UI method");
        return;
    }

    jobject activity_global = env->NewGlobalRef(activity);
    if (!activity_global)
        return;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (g_activity)
            env->DeleteGlobalRef(g_activity);
        g_activity = activity_global;
        g_set_title = set_title;
        g_set_background = set_background;
        g_add_text = add_text;
        g_add_button = add_button;
        g_add_input = add_input;
        g_set_text = set_text;
    }

    (void)npp_mobile_app_entry();
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativeClick(JNIEnv*, jobject, jlong id) {
    if (mobile_on_click)
        mobile_on_click(static_cast<std::int64_t>(id));
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativeTextChanged(JNIEnv* env, jobject,
                                                          jlong id, jstring value) {
    if (!mobile_on_text_changed)
        return;
    const std::string text = from_java_string(env, value);
    // N++ strings use the runtime-managed allocator; the callback may retain this value.
    char* managed_text = npp_str_concat("", text.c_str());
    if (managed_text)
        mobile_on_text_changed(static_cast<std::int64_t>(id), managed_text);
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativePause(JNIEnv*, jobject) {
    if (mobile_on_pause)
        mobile_on_pause();
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativeResume(JNIEnv*, jobject) {
    if (mobile_on_resume)
        mobile_on_resume();
}

extern "C" JNIEXPORT void JNICALL
Java_com_nplusplus_mobile_MainActivity_nativeStop(JNIEnv* env, jobject) {
    std::lock_guard<std::mutex> lock(g_state_mutex);
    if (g_activity)
        env->DeleteGlobalRef(g_activity);
    g_activity = nullptr;
    g_set_title = nullptr;
    g_set_background = nullptr;
    g_add_text = nullptr;
    g_add_button = nullptr;
    g_add_input = nullptr;
    g_set_text = nullptr;
}

extern "C" void npp_mobile_set_title(const char* title) {
    call_string(0, title);
}

extern "C" void npp_mobile_set_background(std::int64_t red,
                                           std::int64_t green,
                                           std::int64_t blue) {
    bool detach = false;
    JNIEnv* env = current_env(detach);
    if (!env)
        return;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (g_activity && g_set_background) {
            env->CallVoidMethod(g_activity, g_set_background,
                                static_cast<jlong>(red),
                                static_cast<jlong>(green),
                                static_cast<jlong>(blue));
            report_and_clear_exception(env, "setting the app background");
        }
    }
    if (detach)
        g_vm->DetachCurrentThread();
}

extern "C" void npp_mobile_add_text(std::int64_t id, const char* text) {
    call_id_string(1, id, text);
}

extern "C" void npp_mobile_add_button(std::int64_t id, const char* text) {
    call_id_string(2, id, text);
}

extern "C" void npp_mobile_add_input(std::int64_t id, const char* hint) {
    call_id_string(4, id, hint);
}

extern "C" void npp_mobile_set_text(std::int64_t id, const char* text) {
    call_id_string(3, id, text);
}
