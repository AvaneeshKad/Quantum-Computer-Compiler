/*
PSEUDOCODE
- The Lexer turns raw source text into a list of tokens.
- It always ends the list with an EndOfFile token.
- It keeps: the text, the current position, and the current line and column.
- Main loop, repeated until the text runs out:
    - skip spaces, new lines and // comments
    - letter: read the whole word
        - if it is a special word (qreg, OPENQASM, ...) make that keyword token
        - otherwise make an Identifier token
    - digit: read the whole number, with a decimal point it is Real, else Integer
    - quote: read a string
    - symbol like [ ] , ; ( ) -> : make a symbol token
    - anything else: throw a CompileError
- Small helpers:
    - peek: look at a character without moving
    - advance: take a character and move forward
    - isAtEnd: has the text run out
    - makeToken: build a token with its position
*/

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "source_location.h"
#include "token.h"

namespace qc {

class Lexer {
public:
    explicit Lexer(std::string source);

    std::vector<Token> tokenize();

private:
    Token nextToken();
    Token readIdentifierOrKeyword();
    Token readNumber();
    Token readString();
    void skipWhitespaceAndComments();
    char peek(std::size_t offset = 0) const;
    char advance();
    bool isAtEnd() const;
    Token makeToken(TokenType type, std::string_view text, SourceLocation start) const;

    std::string source_;
    std::size_t position_ = 0;
    SourceLocation location_;
};

}  // namespace qc
