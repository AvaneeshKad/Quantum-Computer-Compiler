/*
PSEUDOCODE
- Keep a small table of special words (OPENQASM, qreg, creg, measure, pi, ...).
- peek looks at a character without moving, and gives '\0' past the end.
- advance takes the current character and moves on.
    - a new line adds 1 to the line number and resets the column to 1
    - any other character adds 1 to the column
- skipWhitespaceAndComments loops:
    - a space or new line: skip it
    - "//": skip until the end of the line
    - anything else: stop
- nextToken:
    - skip the blanks, remember where this token starts
    - at the end of the text: give EndOfFile
    - letter or underscore: read a word
    - digit (or a dot followed by a digit): read a number
    - quote: read a string
    - otherwise take one character and turn it into a symbol token
      ("-" followed by ">" is the Arrow), or throw if it is unknown
- readIdentifierOrKeyword: collect letters, digits and underscores,
  then look the word up in the special-words table. Found: that keyword
  token. Not found: Identifier.
- readNumber: collect digits. A dot or an exponent (like 1e-3) makes it Real,
  otherwise it is Integer.
- readString: skip the opening quote, collect until the closing quote,
  throw if the line or text ends first.
- tokenize: call nextToken again and again, stop after EndOfFile.
*/

#include "qc/lexer.h"

#include <cctype>
#include <unordered_map>
#include <utility>

#include "qc/error.h"

namespace qc {

namespace {

bool isLetter(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
}

bool isDigit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

const std::unordered_map<std::string, TokenType>& keywordTable() {
    static const std::unordered_map<std::string, TokenType> table{
        {"OPENQASM", TokenType::OpenQasm},
        {"include", TokenType::Include},
        {"qreg", TokenType::QReg},
        {"creg", TokenType::CReg},
        {"gate", TokenType::GateDef},
        {"measure", TokenType::Measure},
        {"barrier", TokenType::Barrier},
        {"pi", TokenType::Pi},
    };
    return table;
}

}  // namespace

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        Token token = nextToken();
        const bool finished = token.type == TokenType::EndOfFile;
        tokens.push_back(std::move(token));
        if (finished) {
            break;
        }
    }
    return tokens;
}

Token Lexer::nextToken() {
    skipWhitespaceAndComments();
    const SourceLocation start = location_;

    if (isAtEnd()) {
        return makeToken(TokenType::EndOfFile, "", start);
    }

    const char c = peek();
    if (isLetter(c)) {
        return readIdentifierOrKeyword();
    }
    if (isDigit(c) || (c == '.' && isDigit(peek(1)))) {
        return readNumber();
    }
    if (c == '"') {
        return readString();
    }

    advance();
    switch (c) {
        case '(': return makeToken(TokenType::LParen, "(", start);
        case ')': return makeToken(TokenType::RParen, ")", start);
        case '[': return makeToken(TokenType::LBracket, "[", start);
        case ']': return makeToken(TokenType::RBracket, "]", start);
        case '{': return makeToken(TokenType::LBrace, "{", start);
        case '}': return makeToken(TokenType::RBrace, "}", start);
        case ',': return makeToken(TokenType::Comma, ",", start);
        case ';': return makeToken(TokenType::Semicolon, ";", start);
        case '+': return makeToken(TokenType::Plus, "+", start);
        case '*': return makeToken(TokenType::Star, "*", start);
        case '/': return makeToken(TokenType::Slash, "/", start);
        case '^': return makeToken(TokenType::Caret, "^", start);
        case '-':
            if (peek() == '>') {
                advance();
                return makeToken(TokenType::Arrow, "->", start);
            }
            return makeToken(TokenType::Minus, "-", start);
        default:
            throw CompileError(std::string("unexpected character '") + c + "'", start);
    }
}

Token Lexer::readIdentifierOrKeyword() {
    const SourceLocation start = location_;
    std::string text;
    while (isLetter(peek()) || isDigit(peek())) {
        text += advance();
    }
    const auto found = keywordTable().find(text);
    if (found != keywordTable().end()) {
        return makeToken(found->second, text, start);
    }
    return makeToken(TokenType::Identifier, text, start);
}

Token Lexer::readNumber() {
    const SourceLocation start = location_;
    std::string text;
    bool isReal = false;

    while (isDigit(peek())) {
        text += advance();
    }
    if (peek() == '.') {
        isReal = true;
        text += advance();
        while (isDigit(peek())) {
            text += advance();
        }
    }
    if (peek() == 'e' || peek() == 'E') {
        const char next = peek(1);
        if (isDigit(next) || ((next == '+' || next == '-') && isDigit(peek(2)))) {
            isReal = true;
            text += advance();
            if (peek() == '+' || peek() == '-') {
                text += advance();
            }
            while (isDigit(peek())) {
                text += advance();
            }
        }
    }
    return makeToken(isReal ? TokenType::Real : TokenType::Integer, text, start);
}

Token Lexer::readString() {
    const SourceLocation start = location_;
    advance();
    std::string text;
    while (!isAtEnd() && peek() != '"' && peek() != '\n') {
        text += advance();
    }
    if (peek() != '"') {
        throw CompileError("unterminated string", start);
    }
    advance();
    return makeToken(TokenType::String, text, start);
}

void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        const char c = peek();
        if (std::isspace(static_cast<unsigned char>(c)) != 0) {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
        } else {
            break;
        }
    }
}

char Lexer::peek(std::size_t offset) const {
    const std::size_t index = position_ + offset;
    return index < source_.size() ? source_[index] : '\0';
}

char Lexer::advance() {
    if (isAtEnd()) {
        return '\0';
    }
    const char c = source_[position_++];
    if (c == '\n') {
        ++location_.line;
        location_.column = 1;
    } else {
        ++location_.column;
    }
    return c;
}

bool Lexer::isAtEnd() const {
    return position_ >= source_.size();
}

Token Lexer::makeToken(TokenType type, std::string_view text, SourceLocation start) const {
    Token token;
    token.type = type;
    token.text = std::string(text);
    token.location = start;
    return token;
}

}  // namespace qc
