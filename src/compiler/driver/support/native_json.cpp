#include "driver/driver_internal.hpp"

#include "semantic/generics.hpp"

#include <set>
#include <string>

namespace npp {
    namespace driver {

        namespace {

            const char* jsonHelperName(const std::string& builtin) {
                if (builtin == "json_get")
                    return "json_field";
                if (builtin == "json_valid")
                    return "json_is_valid";
                if (builtin == "json_type")
                    return "json_value_type";
                if (builtin == "json_array_len")
                    return "json_array_length";
                if (builtin == "json_array_get")
                    return "json_array_item";
                return nullptr;
            }

            bool usesJsonBuiltin(Program& program) {
                bool used = false;
                for (auto& function : program.functions) {
                    if (!function.body)
                        continue;
                    generics::walkCalls(*function.body, [&](CallExpr& call) {
                        if (jsonHelperName(call.callee))
                            used = true;
                    });
                }
                return used;
            }

        } // namespace

        void lowerJsonBuiltinsForNative(Program& program, const fs::path& context) {
            if (!usesJsonBuiltin(program))
                return;

            const fs::path module = resolveStdlibModule("json", context);
            if (module.empty())
                throw std::runtime_error("standard module not found: std.json");

            Program helpers =
                Parser(Lexer(readFile(module)).tokenize(), module.generic_string()).parseProgram();

            std::set<std::string> present;
            for (const auto& function : program.functions)
                present.insert(function.name);
            for (auto& function : helpers.functions) {
                if (!present.contains(function.name)) {
                    program.functions.push_back(std::move(function));
                    present.insert(program.functions.back().name);
                }
            }

            for (auto& function : program.functions) {
                if (!function.body)
                    continue;
                generics::walkCalls(*function.body, [](CallExpr& call) {
                    if (const char* replacement = jsonHelperName(call.callee))
                        call.callee = replacement;
                });
            }
        }

    } // namespace driver
} // namespace npp
