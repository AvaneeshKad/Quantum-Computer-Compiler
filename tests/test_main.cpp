/*
PSEUDOCODE
- A tiny test program with no extra libraries.
- CHECK prints a message and counts a failure when a condition is false.
- Tests:
    - lexer: bell.qasm gives the right token types, ending with EndOfFile
    - lexer: line numbers and // comments
    - parser: bell.qasm gives 2 qubits and the gates H then CX
    - parser: angle math like pi/2 + pi/2, whole-register gates, measure
    - parser: bad input throws a CompileError with the right line
    - optimizer: H H cancels, CX CX cancels, a pair separated by a gate on
      the same qubit does not, rotations merge, rotations to zero vanish
    - emitter: output parses back to the same circuit
    - decomposer: SWAP becomes three CX, CCX only uses basis gates
    - router: a CX between far qubits gets swaps and ends up connected
- The program returns 0 if everything passed, 1 otherwise.
*/

#include <cmath>
#include <iostream>
#include <numbers>
#include <string>
#include <unordered_set>

#include "qc/circuit.h"
#include "qc/compiler.h"
#include "qc/coupling_map.h"
#include "qc/decomposer.h"
#include "qc/error.h"
#include "qc/lexer.h"
#include "qc/parser.h"
#include "qc/qasm_emitter.h"
#include "qc/router.h"

namespace {

int failures = 0;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            std::cerr << "FAILED line " << __LINE__ << ": " #condition "\n"; \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

const std::string kHeader = "OPENQASM 2.0;\nqreg q[3];\ncreg c[3];\n";

qc::Circuit compileBody(const std::string& body, bool optimize) {
    qc::CompilerOptions options;
    options.optimize = optimize;
    return qc::Compiler(options).compile(kHeader + body);
}

void testLexer() {
    const std::string bell =
        "OPENQASM 2.0;\nqreg q[2];\nh q[0];\ncx q[0], q[1];\n";
    const std::vector<qc::Token> tokens = qc::Lexer(bell).tokenize();
    CHECK(tokens.size() == 27);
    CHECK(tokens[0].type == qc::TokenType::OpenQasm);
    CHECK(tokens[1].type == qc::TokenType::Real);
    CHECK(tokens[3].type == qc::TokenType::QReg);
    CHECK(tokens[4].type == qc::TokenType::Identifier);
    CHECK(tokens[4].text == "q");
    CHECK(tokens.back().type == qc::TokenType::EndOfFile);

    const std::vector<qc::Token> empty = qc::Lexer("").tokenize();
    CHECK(empty.size() == 1);
    CHECK(empty[0].type == qc::TokenType::EndOfFile);

    const std::vector<qc::Token> commented = qc::Lexer("// hello\n  h").tokenize();
    CHECK(commented[0].text == "h");
    CHECK(commented[0].location.line == 2);
    CHECK(commented[0].location.column == 3);

    const std::vector<qc::Token> arrow = qc::Lexer("-> - 1e-3").tokenize();
    CHECK(arrow[0].type == qc::TokenType::Arrow);
    CHECK(arrow[1].type == qc::TokenType::Minus);
    CHECK(arrow[2].type == qc::TokenType::Real);
}

void testParser() {
    const qc::Circuit bell = compileBody("h q[0];\ncx q[0], q[1];\n", false);
    CHECK(bell.numQubits() == 3);
    CHECK(bell.numClbits() == 3);
    CHECK(bell.size() == 2);
    CHECK(bell.gates()[0].type == qc::GateType::H);
    CHECK(bell.gates()[1].type == qc::GateType::CX);
    CHECK(bell.gates()[1].qubits[0] == 0);
    CHECK(bell.gates()[1].qubits[1] == 1);
    CHECK(bell.depth() == 2);

    const qc::Circuit angle = compileBody("rz(pi/2 + pi/2) q[0];\n", false);
    CHECK(std::abs(angle.gates()[0].params[0] - std::numbers::pi) < 1e-12);

    const qc::Circuit power = compileBody("rz(-2^2) q[0];\n", false);
    CHECK(std::abs(power.gates()[0].params[0] + 4.0) < 1e-12);

    const qc::Circuit everyone = compileBody("h q;\n", false);
    CHECK(everyone.size() == 3);

    const qc::Circuit measured = compileBody("measure q[1] -> c[2];\n", false);
    CHECK(measured.gates()[0].type == qc::GateType::Measure);
    CHECK(measured.gates()[0].clbit.value() == 2);

    const qc::Circuit measuredAll = compileBody("measure q -> c;\n", false);
    CHECK(measuredAll.size() == 3);

    bool threw = false;
    try {
        compileBody("h q[0];\nfoo q[1];\n", false);
    } catch (const qc::CompileError& error) {
        threw = true;
        CHECK(error.location().line == 5);
    }
    CHECK(threw);

    threw = false;
    try {
        compileBody("cx q[0], q[0];\n", false);
    } catch (const qc::CompileError&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        compileBody("h q[7];\n", false);
    } catch (const qc::CompileError&) {
        threw = true;
    }
    CHECK(threw);
}

void testOptimizer() {
    CHECK(compileBody("h q[0];\nh q[0];\n", true).size() == 0);
    CHECK(compileBody("cx q[0], q[1];\ncx q[0], q[1];\n", true).size() == 0);
    CHECK(compileBody("cx q[0], q[1];\ncx q[1], q[0];\n", true).size() == 2);
    CHECK(compileBody("h q[0];\nx q[0];\nh q[0];\n", true).size() == 3);
    CHECK(compileBody("h q[0];\nh q[1];\nh q[0];\n", true).size() == 1);
    CHECK(compileBody("x q[0];\nh q[0];\nh q[0];\nx q[0];\n", true).size() == 0);
    CHECK(compileBody("s q[0];\nsdg q[0];\n", true).size() == 0);
    CHECK(compileBody("h q[0];\nbarrier q[0];\nh q[0];\n", true).size() == 3);

    const qc::Circuit merged = compileBody("rz(0.25) q[0];\nrz(0.5) q[0];\n", true);
    CHECK(merged.size() == 1);
    CHECK(std::abs(merged.gates()[0].params[0] - 0.75) < 1e-12);

    CHECK(compileBody("rz(0.5) q[0];\nrz(-0.5) q[0];\n", true).size() == 0);
}

void testEmitter() {
    const std::string body = "h q[0];\ncx q[0], q[1];\nrz(pi/4) q[2];\nmeasure q[0] -> c[0];\n";
    const qc::Circuit first = compileBody(body, false);
    const std::string text = qc::QasmEmitter().emit(first);
    const qc::Circuit second = qc::Compiler().compile(text);
    CHECK(second.numQubits() == first.numQubits());
    CHECK(second.size() == first.size());
    for (std::size_t i = 0; i < first.size(); ++i) {
        CHECK(first.gates()[i].type == second.gates()[i].type);
        CHECK(first.gates()[i].qubits == second.gates()[i].qubits);
    }
}

void testDecomposer() {
    const std::unordered_set<qc::GateType> basis{qc::GateType::CX, qc::GateType::U3,
                                                 qc::GateType::RZ};
    qc::Circuit input(3, 0);
    qc::Gate swapGate;
    swapGate.type = qc::GateType::Swap;
    swapGate.qubits = {0, 1};
    input.addGate(swapGate);
    qc::Gate toffoli;
    toffoli.type = qc::GateType::CCX;
    toffoli.qubits = {0, 1, 2};
    input.addGate(toffoli);

    qc::Decomposer decomposer(basis);
    const qc::Circuit output = decomposer.run(input);
    CHECK(output.gates()[0].type == qc::GateType::CX);
    CHECK(output.gates()[1].type == qc::GateType::CX);
    CHECK(output.gates()[2].type == qc::GateType::CX);
    for (const qc::Gate& gate : output.gates()) {
        CHECK(basis.count(gate.type) > 0);
    }
}

void testRouter() {
    qc::Circuit input(3, 0);
    qc::Gate far;
    far.type = qc::GateType::CX;
    far.qubits = {0, 2};
    input.addGate(far);

    const qc::CouplingMap line = qc::CouplingMap::linear(3);
    CHECK(line.areConnected(0, 1));
    CHECK(!line.areConnected(0, 2));
    CHECK(line.shortestPath(0, 2).size() == 3);

    qc::Router router(line);
    const qc::Circuit output = router.run(input);
    CHECK(output.size() == 2);
    CHECK(output.gates()[0].type == qc::GateType::Swap);
    CHECK(output.gates()[1].type == qc::GateType::CX);
    CHECK(line.areConnected(output.gates()[1].qubits[0], output.gates()[1].qubits[1]));
}

}  // namespace

int main() {
    testLexer();
    testParser();
    testOptimizer();
    testEmitter();
    testDecomposer();
    testRouter();
    if (failures == 0) {
        std::cout << "all tests passed\n";
        return 0;
    }
    std::cerr << failures << " check(s) failed\n";
    return 1;
}
