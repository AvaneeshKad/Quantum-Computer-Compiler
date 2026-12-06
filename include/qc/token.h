/*
PSEUDOCODE
- A token is one small chunk of the source text, like "cx", "[" or "2".
- TokenType is the menu of kinds of chunks:
    - special words (OPENQASM, qreg, creg, measure, ...)
    - names and numbers (Identifier, Integer, Real, String, Pi)
    - symbols ( ) [ ] { } , ; ->
    - math symbols for angles (+ - * / ^)
    - EndOfFile, a marker added at the very end
- Gate names like h and cx are plain Identifiers, not special words.
- A Token = its type + the exact text + where it was found.
*/

#pragma once

#include <string>

#include "source_location.h"

namespace qc {

enum class TokenType {
    OpenQasm, Include, QReg, CReg, GateDef, Measure, Barrier,
    Identifier, Integer, Real, String, Pi,
    LParen, RParen, LBracket, RBracket, LBrace, RBrace,
    Comma, Semicolon, Arrow,
    Plus, Minus, Star, Slash, Caret,
    EndOfFile
};

struct Token {
    TokenType type = TokenType::EndOfFile;
    std::string text;
    SourceLocation location;
};

}  // namespace qc
