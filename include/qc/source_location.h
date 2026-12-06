/*
PSEUDOCODE
- Remember a spot in the source file: a line number and a column number.
- Both start at 1, like in a text editor.
- Tokens and errors carry one of these so messages can say "line 3".
*/

#pragma once

#include <cstddef>

namespace qc {

struct SourceLocation {
    std::size_t line = 1;
    std::size_t column = 1;
};

}  // namespace qc
