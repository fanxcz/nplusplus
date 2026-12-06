#include "embed/npp_embed.h"

#include <cstdio>
#include <cstring>

static NppValue native_mul(NppValue* args, int argc, void*) {
    NppValue out{};
    out.kind = NPP_I64;
    out.i = argc == 2 ? args[0].i * args[1].i : 0;
    return out;
}

static NppValue native_void(NppValue*, int, void*) {
    NppValue out{};
    out.kind = NPP_VOID;
    return out;
}

int main() {
    if (npp_embed_load(nullptr, "fn main() {}") == 0) {
        std::printf("null VM load unexpectedly succeeded\n");
        return 1;
    }

    NppEmbed* vm = npp_embed_new();
    if (!vm) {
        std::printf("VM allocation failed\n");
        return 1;
    }
    const char* src = "extern \"C\" fn mul(a: i64, b: i64) -> i64;\n"
                      "fn add(a: i64, b: i64) -> i64 { return a + b }\n"
                      "fn use_mul(a: i64, b: i64) -> i64 { return mul(a, b) }\n"
                      "fn greeting() -> string { return \"hello\" }\n"
                      "fn echo(value: string) -> string { return value }\n"
                      "fn make_array() -> [i64; 3] { return [1, 2, 3] }\n"
                      "extern \"C\" fn no_op() -> void;\n"
                      "fn invoke_no_op() { no_op() }\n";

    if (npp_embed_load(vm, src) != 0) {
        std::printf("load failed: %s\n", npp_embed_error(vm));
        return 1;
    }
    if (npp_embed_load(vm, nullptr) == 0 ||
        std::strstr(npp_embed_error(vm), "source") == nullptr) {
        std::printf("null source was not rejected\n");
        return 1;
    }

    if (npp_embed_call(vm, "add", nullptr, 1, nullptr) == 0 ||
        std::strstr(npp_embed_error(vm), "argument array") == nullptr) {
        std::printf("null argument array was not rejected\n");
        return 1;
    }
    if (npp_embed_call(vm, "add", nullptr, -1, nullptr) == 0 ||
        std::strstr(npp_embed_error(vm), "negative") == nullptr) {
        std::printf("negative argument count was not rejected\n");
        return 1;
    }
    NppValue invalid{};
    invalid.kind = 99;
    if (npp_embed_call(vm, "add", &invalid, 1, nullptr) == 0 ||
        std::strstr(npp_embed_error(vm), "invalid NppValue kind") == nullptr) {
        std::printf("invalid value kind was not rejected\n");
        return 1;
    }
    NppValue invalid_string{};
    invalid_string.kind = NPP_STR;
    invalid_string.s = nullptr;
    if (npp_embed_call(vm, "echo", &invalid_string, 1, nullptr) == 0 ||
        std::strstr(npp_embed_error(vm), "non-null string pointer") == nullptr) {
        std::printf("null NPP_STR was not rejected\n");
        return 1;
    }
    NppValue greeting{};
    if (npp_embed_call(vm, "greeting", nullptr, 0, &greeting) != 0 ||
        greeting.kind != NPP_STR || std::strcmp(greeting.s, "hello") != 0) {
        std::printf("string result failed: %s\n", npp_embed_error(vm));
        return 1;
    }

    NppValue echo_arg{};
    echo_arg.kind = NPP_STR;
    echo_arg.s = greeting.s;
    NppValue echoed{};
    if (npp_embed_call(vm, "echo", &echo_arg, 1, &echoed) != 0 ||
        echoed.kind != NPP_STR || std::strcmp(echoed.s, "hello") != 0) {
        std::printf("previous result string argument failed: %s\n", npp_embed_error(vm));
        return 1;
    }

    NppValue unsupported{};
    if (npp_embed_call(vm, "make_array", nullptr, 0, &unsupported) == 0 ||
        std::strstr(npp_embed_error(vm), "unsupported N++ value kind") == nullptr) {
        std::printf("aggregate return was not rejected by the C API\n");
        return 1;
    }

    if (npp_embed_reload(vm, "fn broken(") == 0) {
        std::printf("invalid syntax reload unexpectedly succeeded\n");
        return 1;
    }
    if (npp_embed_reload(vm, "fn add() -> i64 { return \"bad\" }") == 0) {
        std::printf("invalid semantic reload unexpectedly succeeded\n");
        return 1;
    }

    npp_embed_register(vm, "mul", native_mul, nullptr);
    npp_embed_register(vm, "no_op", native_void, nullptr);
    if (npp_embed_call(vm, "invoke_no_op", nullptr, 0, nullptr) != 0) {
        std::printf("NPP_VOID host callback failed: %s\n", npp_embed_error(vm));
        return 1;
    }

    NppValue args[2]{};
    args[0].kind = NPP_I64;
    args[0].i = 20;
    args[1].kind = NPP_I64;
    args[1].i = 22;
    NppValue out{};
    if (npp_embed_call(vm, "add", args, 2, &out) != 0 || out.kind != NPP_I64 || out.i != 42) {
        std::printf("active program was not preserved after failed reload: %s\n",
                    npp_embed_error(vm));
        return 1;
    }
    if (npp_embed_call(vm, "use_mul", args, 2, &out) != 0 || out.i != 440) {
        std::printf("native call failed: %s\n", npp_embed_error(vm));
        return 1;
    }

    npp_embed_set_budget(vm, 1);
    if (npp_embed_call(vm, "add", args, 2, nullptr) == 0) {
        std::printf("budget was not enforced\n");
        return 1;
    }
    if (std::strstr(npp_embed_error(vm), "NX5004") == nullptr) {
        std::printf("wrong budget diagnostic: %s\n", npp_embed_error(vm));
        return 1;
    }

    npp_embed_free(vm);
    std::puts("embed smoke: PASS");
    return 0;
}
