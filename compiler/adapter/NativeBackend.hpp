#pragma once

#include "CompilerAdapter.hpp"

#include <memory>

namespace qumulus::compiler
{

[[nodiscard]] std::unique_ptr<CompilerBackend> CreateNativeBackend();

} // namespace qumulus::compiler
