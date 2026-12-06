/*
PSEUDOCODE
- Build the error message as: "line L, column C: the message".
- Pass that text to the normal runtime error, so what() prints it.
- Keep the location so callers can ask for it later.
*/

#include "qc/error.h"

#include <string>

namespace qc {

CompileError::CompileError(const std::string& message, SourceLocation location)
    : std::runtime_error("line " + std::to_string(location.line) +
                         ", column " + std::to_string(location.column) +
                         ": " + message),
      location_(location) {}

SourceLocation CompileError::location() const noexcept {
    return location_;
}

}  // namespace qc
