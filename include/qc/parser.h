/*
PSEUDOCODE
- The Parser reads the token list and builds a Circuit.
- It walks the tokens one statement at a time (recursive descent).
- Each statement kind has its own small function:
    - header (OPENQASM 2.0;)
    - include
    - register declaration (qreg q[2]; and creg c[2];)
    - gate application (h q[0]; cx q[0], q[1];)
    - measure (measure q[0] -> c[0];)
    - barrier
- It remembers each register's name, where it starts and how big it is,
  so q[1] in register r can become one global qubit number.
- An argument like q[0] means one qubit, a bare q means the whole register.
- Angles can be math, like pi/2, so there are small functions for it,
  from weakest to strongest binding: + -, then * /, then unary minus, then ^, then numbers and pi.
- Token helpers:
    - peek: look at the current token
    - advance: take it and move on
    - check: is the current token this type
    - match: if it is, take it and say yes
    - expect: it must be this type, else throw a CompileError with a message
- Gates are collected first and put into the Circuit at the end,
  once the final qubit count is known.
- Custom gate blocks are not handled yet.
*/

#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "circuit.h"
#include "gate.h"
#include "token.h"

namespace qc {

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    Circuit parse();

private:
    struct Register {
        std::size_t offset = 0;
        std::size_t size = 0;
    };

    void parseHeader();
    void parseInclude();
    void parseStatement();
    void parseRegisterDeclaration();
    void parseGateApplication();
    void parseMeasure();
    void parseBarrier();

    std::vector<std::size_t> parseArgument(
        const std::unordered_map<std::string, Register>& registers);

    double parseExpression();
    double parseTerm();
    double parseUnary();
    double parsePower();
    double parsePrimary();

    const Token& peek() const;
    const Token& advance();
    bool check(TokenType type) const;
    bool match(TokenType type);
    const Token& expect(TokenType type, const std::string& message);

    std::vector<Token> tokens_;
    std::size_t current_ = 0;
    std::unordered_map<std::string, Register> qregs_;
    std::unordered_map<std::string, Register> cregs_;
    std::size_t numQubits_ = 0;
    std::size_t numClbits_ = 0;
    std::vector<Gate> pendingGates_;
};

}  // namespace qc
