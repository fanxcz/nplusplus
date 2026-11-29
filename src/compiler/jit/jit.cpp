#include "jit/jit.hpp"

#ifdef NPP_ENABLE_JIT
extern "C" void* npp_jit_compile_add();
#endif

namespace npp::jit {

    bool available() {
#ifdef NPP_ENABLE_JIT
        return true;
#else
        return false;
#endif
    }

    AddFn add() {
#ifdef NPP_ENABLE_JIT
        static AddFn fn = reinterpret_cast<AddFn>(npp_jit_compile_add());
        return fn;
#else
        return nullptr;
#endif
    }

} // namespace npp::jit
