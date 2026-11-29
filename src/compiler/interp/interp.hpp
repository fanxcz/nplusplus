#pragma once
#include "ast/ast.hpp"
#include "interp/value.hpp"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace npp::interp {

    class Interp {
        Program& prog_;
        std::unordered_map<std::string, Function*> funcs_;
        std::vector<std::unordered_map<std::string, Value>> frames_;
        std::vector<std::pair<Expr*, std::unordered_map<std::string, Value>>> defers_;
        Value return_;
        bool returned_ = false;

    public:
        explicit Interp(Program& program);
        Value run();

    private:
        Value eval(Expr* e);
        void exec(Stmt* s);
        void execBlock(Block* b);
        Value call(const std::string& name, std::vector<Value>& args);
        Value& lookup(const std::string& name);
        void runDefers();
    };

} // namespace npp::interp
