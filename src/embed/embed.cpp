#include "embed/npp_embed.h"

#include "interp/interp.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "semantic/semantic.hpp"

#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct NppEmbed {
    std::unique_ptr<npp::Program> program;
    std::unique_ptr<npp::interp::Interp> interp;
    std::string last_result;
    std::unordered_map<std::string, std::pair<NppNativeFn, void*>> natives;
    std::string error;
    unsigned long long budget = 0;
};

namespace {

    npp::interp::Value from_c(NppValue v) {
        switch (v.kind) {
        case NPP_I64:
            return npp::interp::Value::i64(v.i);
        case NPP_F64:
            return npp::interp::Value::f64(v.f);
        case NPP_BOOL:
            return npp::interp::Value::boolean(v.i != 0);
        case NPP_STR:
            if (!v.s)
                throw std::invalid_argument("NPP_STR value must contain a non-null string pointer");
            return npp::interp::Value::str(v.s);
        case NPP_VOID:
            return npp::interp::Value::void_();
        default:
            throw std::invalid_argument("invalid NppValue kind");
        }
    }

    NppValue to_c(const npp::interp::Value& v) {
        NppValue out{};
        switch (v.kind) {
        case npp::interp::Value::Kind::I64:
            out.kind = NPP_I64;
            out.i = v.i;
            break;
        case npp::interp::Value::Kind::F64:
            out.kind = NPP_F64;
            out.f = v.f;
            break;
        case npp::interp::Value::Kind::Bool:
            out.kind = NPP_BOOL;
            out.i = v.b ? 1 : 0;
            break;
        case npp::interp::Value::Kind::Str:
            out.kind = NPP_STR;
            out.s = v.s.c_str();
            break;
        case npp::interp::Value::Kind::Void:
            out.kind = NPP_VOID;
            break;
        default:
            throw std::invalid_argument("unsupported N++ value kind at the C embedding boundary");
        }
        return out;
    }

    npp::interp::Interp::NativeFn adapter(NppNativeFn cfn, void* user) {
        return [cfn, user](std::vector<npp::interp::Value>& args) {
            std::vector<NppValue> values;
            values.reserve(args.size());
            for (const auto& arg : args)
                values.push_back(to_c(arg));
            return from_c(cfn(values.data(), static_cast<int>(values.size()), user));
        };
    }

    void set_error(NppEmbed* vm, const char* message) noexcept {
        if (!vm || !message)
            return;
        try {
            vm->error = message;
        } catch (...) {
            // Do not let an allocation failure escape through the C ABI.
        }
    }

    bool rebuild(NppEmbed* vm, const char* source) {
        try {
            // Build the replacement away from the active VM. Interp stores a
            // reference to Program, so both candidates need stable heap storage
            // until the pair is swapped into the live handle.
            auto candidate_program = std::make_unique<npp::Program>(
                npp::Parser(npp::Lexer(source).tokenize()).parseProgram());
            npp::SemanticAnalyzer().analyze(*candidate_program);

            auto candidate_interp =
                std::make_unique<npp::interp::Interp>(*candidate_program);
            for (const auto& [name, fn] : vm->natives)
                candidate_interp->register_native(name, adapter(fn.first, fn.second));
            if (vm->budget)
                candidate_interp->set_budget(static_cast<std::size_t>(vm->budget));

            // Commit only after every stage succeeds. Locals own the old
            // interpreter and Program; destruction order keeps the AST alive
            // until its interpreter has been destroyed.
            vm->program.swap(candidate_program);
            vm->interp.swap(candidate_interp);
            vm->error.clear();
            return true;
        } catch (const std::exception& e) {
            set_error(vm, e.what());
            return false;
        } catch (...) {
            set_error(vm, "unknown exception while loading source");
            return false;
        }
    }

} // namespace

extern "C" {

NppEmbed* npp_embed_new(void) {
    try {
        return new NppEmbed();
    } catch (...) {
        return nullptr;
    }
}

void npp_embed_free(NppEmbed* vm) {
    delete vm;
}

int npp_embed_load(NppEmbed* vm, const char* source) {
    if (!vm)
        return 1;
    if (!source) {
        set_error(vm, "source must not be null");
        return 1;
    }
    return rebuild(vm, source) ? 0 : 1;
}

int npp_embed_reload(NppEmbed* vm, const char* source) {
    return npp_embed_load(vm, source);
}

int npp_embed_call(NppEmbed* vm, const char* name, NppValue* args, int argc, NppValue* out) {
    if (!vm)
        return 1;
    if (!name) {
        set_error(vm, "function name must not be null");
        return 1;
    }
    if (!vm->interp) {
        set_error(vm, "no program is loaded");
        return 1;
    }
    if (argc < 0) {
        set_error(vm, "argument count must not be negative");
        return 1;
    }
    if (argc > 0 && !args) {
        set_error(vm, "argument array must not be null when argc is positive");
        return 1;
    }
    try {
        std::vector<npp::interp::Value> values;
        values.reserve(static_cast<std::size_t>(argc > 0 ? argc : 0));
        for (int i = 0; i < argc; ++i)
            values.push_back(from_c(args[i]));

        // Copy input strings above before invalidating the previous result. This
        // lets hosts pass the previous call's returned string as the next input.
        vm->last_result.clear();
        npp::interp::Value result = vm->interp->call_named(name, values);
        if (out) {
            NppValue converted = to_c(result);
            if (converted.kind == NPP_STR) {
                vm->last_result = result.s;
                converted.s = vm->last_result.c_str();
            }
            *out = converted;
        }
        vm->error.clear();
        return 0;
    } catch (const std::exception& e) {
        set_error(vm, e.what());
        return 1;
    } catch (...) {
        set_error(vm, "unknown exception while calling N++ function");
        return 1;
    }
}

void npp_embed_register(NppEmbed* vm, const char* name, NppNativeFn fn, void* user) {
    if (!vm || !name || !fn)
        return;
    try {
        vm->natives[name] = {fn, user};
        if (vm->interp)
            vm->interp->register_native(name, adapter(fn, user));
        vm->error.clear();
    } catch (const std::exception& e) {
        set_error(vm, e.what());
    } catch (...) {
        set_error(vm, "unknown exception while registering native function");
    }
}

void npp_embed_set_budget(NppEmbed* vm, unsigned long long steps) {
    if (!vm)
        return;
    vm->budget = steps;
    if (vm->interp)
        vm->interp->set_budget(static_cast<std::size_t>(steps));
}

unsigned long long npp_embed_steps(const NppEmbed* vm) {
    return vm && vm->interp ? vm->interp->steps() : 0;
}

const char* npp_embed_error(const NppEmbed* vm) {
    return vm ? vm->error.c_str() : "no vm";
}

} // extern "C"
