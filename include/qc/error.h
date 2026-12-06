/*
PSEUDOCODE
- CompileError is the problem report the compiler throws when the input is bad.
- It holds a message, like "unknown gate foo".
- It also holds where the problem is (line and column).
- Anyone catching it can print both.
*/

#pragma once

#include <stdexcept>
#include <string>

#include "source_location.h"

namespace qc {

class CompileError : public std::runtime_error {
public:
    CompileError(const std::string& message, SourceLocation location);

    SourceLocation location() const noexcept;

private:
    SourceLocation location_;
};

}  // namespace qc
