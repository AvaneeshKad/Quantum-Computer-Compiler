/*
PSEUDOCODE
- The parser walks the token list from left to right.
- Token helpers:
    - peek: the current token
    - advance: return the current token and step forward (never past EndOfFile)
    - check: is the current token this type
    - match: if it is, step forward and say yes
    - expect: it must be this type, otherwise throw with a helpful message
- parse:
    - read the header, then read statements until EndOfFile
    - build a Circuit with the final qubit and classical bit counts
    - add all the collected gates to it
- parseHeader: needs OPENQASM, the number 2.0, and a semicolon.
- parseInclude: needs include, a string, and a semicolon. The standard gates
  are built in, so nothing else happens.
- parseStatement: look at the first token and pick the right function:
    include, qreg or creg, measure, barrier, a gate name.
  A "gate" definition is rejected as not supported yet.
- parseRegisterDeclaration: read the name and the size. Remember where this
  register starts in the global numbering (its offset) and add its size to
  the total. Reject empty sizes and repeated names.
- parseArgument: read q[2] (one number) or q (every number in the register).
  Reject unknown registers and indexes that are too big.
- parseGateApplication:
    - read the gate name and check it exists
    - read the angles inside ( ) if there are any, and check how many
    - read the qubit arguments separated by commas
    - if an argument is a whole register, repeat the gate across it
      (h q; means h on every qubit; cx a, b; pairs them up)
    - reject a gate that uses the same qubit twice
- parseMeasure: read qubits, an arrow, classical bits, and make one measure
  per pair. Both sides must be the same size.
- parseBarrier: read the qubits and make one barrier over them (no repeats).
- Angle math, from the loosest to the tightest binding:
    - parseExpression: + and -
    - parseTerm: * and /
    - parseUnary: a leading minus or plus
    - parsePower: ^, which groups from the right
    - parsePrimary: a number, pi, or something inside ( )
*/

#include "qc/parser.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>

#include "qc/error.h"

namespace qc {

namespace {

std::size_t toIndex(const Token& token) {
    try {
        return static_cast<std::size_t>(std::stoull(token.text));
    } catch (const std::exception&) {
        throw CompileError("number '" + token.text + "' is too large", token.location);
    }
}

bool hasRepeatedQubit(const std::vector<std::size_t>& qubits) {
    for (std::size_t i = 0; i < qubits.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (qubits[i] == qubits[j]) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {
    if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile) {
        Token end;
        end.type = TokenType::EndOfFile;
        if (!tokens_.empty()) {
            end.location = tokens_.back().location;
        }
        tokens_.push_back(end);
    }
}

Circuit Parser::parse() {
    parseHeader();
    while (!check(TokenType::EndOfFile)) {
        parseStatement();
    }
    Circuit circuit(numQubits_, numClbits_);
    for (Gate& gate : pendingGates_) {
        circuit.addGate(std::move(gate));
    }
    pendingGates_.clear();
    return circuit;
}

void Parser::parseHeader() {
    expect(TokenType::OpenQasm, "a program must start with OPENQASM 2.0;");
    const Token& version = expect(TokenType::Real, "expected the version number 2.0");
    if (version.text != "2.0") {
        throw CompileError("only OPENQASM 2.0 is supported", version.location);
    }
    expect(TokenType::Semicolon, "expected ';' after the version");
}

void Parser::parseInclude() {
    expect(TokenType::Include, "expected include");
    expect(TokenType::String, "expected a file name in quotes after include");
    expect(TokenType::Semicolon, "expected ';' after include");
}

void Parser::parseStatement() {
    switch (peek().type) {
        case TokenType::Include:
            parseInclude();
            break;
        case TokenType::QReg:
        case TokenType::CReg:
            parseRegisterDeclaration();
            break;
        case TokenType::Measure:
            parseMeasure();
            break;
        case TokenType::Barrier:
            parseBarrier();
            break;
        case TokenType::Identifier:
            parseGateApplication();
            break;
        case TokenType::GateDef:
            throw CompileError("custom gate definitions are not supported yet", peek().location);
        default:
            throw CompileError("unexpected '" + peek().text + "'", peek().location);
    }
}

void Parser::parseRegisterDeclaration() {
    const bool isQuantum = peek().type == TokenType::QReg;
    advance();

    const Token name = expect(TokenType::Identifier, "expected a register name");
    expect(TokenType::LBracket, "expected '[' after the register name");
    const Token sizeToken = expect(TokenType::Integer, "expected the register size");
    const std::size_t size = toIndex(sizeToken);
    expect(TokenType::RBracket, "expected ']' after the register size");
    expect(TokenType::Semicolon, "expected ';' after the register declaration");

    if (size == 0) {
        throw CompileError("a register needs at least one bit", sizeToken.location);
    }
    if (qregs_.count(name.text) > 0 || cregs_.count(name.text) > 0) {
        throw CompileError("register '" + name.text + "' is already declared", name.location);
    }

    Register reg;
    reg.size = size;
    if (isQuantum) {
        reg.offset = numQubits_;
        numQubits_ += size;
        qregs_[name.text] = reg;
    } else {
        reg.offset = numClbits_;
        numClbits_ += size;
        cregs_[name.text] = reg;
    }
}

std::vector<std::size_t> Parser::parseArgument(
    const std::unordered_map<std::string, Register>& registers) {
    const Token name = expect(TokenType::Identifier, "expected a register name");
    const auto found = registers.find(name.text);
    if (found == registers.end()) {
        throw CompileError("unknown register '" + name.text + "'", name.location);
    }
    const Register& reg = found->second;

    std::vector<std::size_t> indices;
    if (match(TokenType::LBracket)) {
        const Token indexToken = expect(TokenType::Integer, "expected an index");
        const std::size_t index = toIndex(indexToken);
        expect(TokenType::RBracket, "expected ']' after the index");
        if (index >= reg.size) {
            throw CompileError("index " + std::to_string(index) + " is out of range for '" +
                                   name.text + "'",
                               indexToken.location);
        }
        indices.push_back(reg.offset + index);
    } else {
        for (std::size_t i = 0; i < reg.size; ++i) {
            indices.push_back(reg.offset + i);
        }
    }
    return indices;
}

void Parser::parseGateApplication() {
    const Token nameToken = advance();
    const std::optional<GateType> type = gateFromName(nameToken.text);
    if (!type || *type == GateType::Measure || *type == GateType::Barrier) {
        throw CompileError("unknown gate '" + nameToken.text + "'", nameToken.location);
    }

    std::vector<double> params;
    if (match(TokenType::LParen)) {
        if (!check(TokenType::RParen)) {
            do {
                params.push_back(parseExpression());
            } while (match(TokenType::Comma));
        }
        expect(TokenType::RParen, "expected ')' after the angles");
    }
    if (params.size() != paramCount(*type)) {
        throw CompileError("gate '" + nameToken.text + "' takes " +
                               std::to_string(paramCount(*type)) + " angle(s)",
                           nameToken.location);
    }

    std::vector<std::vector<std::size_t>> arguments;
    do {
        arguments.push_back(parseArgument(qregs_));
    } while (match(TokenType::Comma));
    expect(TokenType::Semicolon, "expected ';' after the gate");

    const std::size_t expected = *qubitCount(*type);
    if (arguments.size() != expected) {
        throw CompileError("gate '" + nameToken.text + "' takes " + std::to_string(expected) +
                               " qubit(s)",
                           nameToken.location);
    }

    std::size_t repeat = 1;
    for (const std::vector<std::size_t>& argument : arguments) {
        if (argument.size() > 1) {
            if (repeat > 1 && argument.size() != repeat) {
                throw CompileError("registers have different sizes", nameToken.location);
            }
            repeat = argument.size();
        }
    }

    for (std::size_t i = 0; i < repeat; ++i) {
        Gate gate;
        gate.type = *type;
        gate.params = params;
        for (const std::vector<std::size_t>& argument : arguments) {
            gate.qubits.push_back(argument.size() > 1 ? argument[i] : argument[0]);
        }
        if (hasRepeatedQubit(gate.qubits)) {
            throw CompileError("gate '" + nameToken.text + "' uses the same qubit twice",
                               nameToken.location);
        }
        pendingGates_.push_back(std::move(gate));
    }
}

void Parser::parseMeasure() {
    const Token keyword = advance();
    const std::vector<std::size_t> qubits = parseArgument(qregs_);
    expect(TokenType::Arrow, "expected '->' in measure");
    const std::vector<std::size_t> bits = parseArgument(cregs_);
    expect(TokenType::Semicolon, "expected ';' after measure");

    if (qubits.size() != bits.size()) {
        throw CompileError("measure needs as many classical bits as qubits", keyword.location);
    }
    for (std::size_t i = 0; i < qubits.size(); ++i) {
        Gate gate;
        gate.type = GateType::Measure;
        gate.qubits = {qubits[i]};
        gate.clbit = bits[i];
        pendingGates_.push_back(std::move(gate));
    }
}

void Parser::parseBarrier() {
    advance();
    Gate gate;
    gate.type = GateType::Barrier;
    do {
        for (std::size_t qubit : parseArgument(qregs_)) {
            if (std::find(gate.qubits.begin(), gate.qubits.end(), qubit) == gate.qubits.end()) {
                gate.qubits.push_back(qubit);
            }
        }
    } while (match(TokenType::Comma));
    expect(TokenType::Semicolon, "expected ';' after barrier");
    pendingGates_.push_back(std::move(gate));
}

double Parser::parseExpression() {
    double value = parseTerm();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        const bool isPlus = advance().type == TokenType::Plus;
        const double right = parseTerm();
        value = isPlus ? value + right : value - right;
    }
    return value;
}

double Parser::parseTerm() {
    double value = parseUnary();
    while (check(TokenType::Star) || check(TokenType::Slash)) {
        const Token op = advance();
        const double right = parseUnary();
        if (op.type == TokenType::Star) {
            value *= right;
        } else {
            if (right == 0.0) {
                throw CompileError("division by zero in an angle", op.location);
            }
            value /= right;
        }
    }
    return value;
}

double Parser::parseUnary() {
    if (match(TokenType::Minus)) {
        return -parseUnary();
    }
    if (match(TokenType::Plus)) {
        return parseUnary();
    }
    return parsePower();
}

double Parser::parsePower() {
    const double base = parsePrimary();
    if (match(TokenType::Caret)) {
        return std::pow(base, parseUnary());
    }
    return base;
}

double Parser::parsePrimary() {
    if (check(TokenType::Integer) || check(TokenType::Real)) {
        return std::stod(advance().text);
    }
    if (match(TokenType::Pi)) {
        return std::numbers::pi;
    }
    if (match(TokenType::LParen)) {
        const double value = parseExpression();
        expect(TokenType::RParen, "expected ')'");
        return value;
    }
    throw CompileError("expected a number, pi or '('", peek().location);
}

const Token& Parser::peek() const {
    return tokens_[current_];
}

const Token& Parser::advance() {
    const Token& token = tokens_[current_];
    if (token.type != TokenType::EndOfFile) {
        ++current_;
    }
    return token;
}

bool Parser::check(TokenType type) const {
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

const Token& Parser::expect(TokenType type, const std::string& message) {
    if (check(type)) {
        return advance();
    }
    throw CompileError(message, peek().location);
}

}  // namespace qc
