#pragma once
#include <cstdint>

namespace npp::jit {

    using AddFn = std::int64_t (*)(std::int64_t, std::int64_t);

    bool available();
    AddFn add();

} // namespace npp::jit
