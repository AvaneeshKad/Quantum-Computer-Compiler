/*
PSEUDOCODE
- compile runs the stages in order:
    1. Lexer turns the text into tokens
    2. Parser turns the tokens into a Circuit
    3. a pass manager runs the passes you switched on:
        - decompose into the hardware gates (if a basis was given)
        - route onto the chip (if a coupling map was given)
        - decompose again, because routing adds swaps (only if both were given)
        - optimize: cancel inverses, merge rotations, cancel inverses again
    4. return the final Circuit
- compileToQasm compiles and then writes the Circuit back as QASM text.
*/

#include "qc/compiler.h"

#include <memory>
#include <utility>

#include "qc/decomposer.h"
#include "qc/lexer.h"
#include "qc/optimizer.h"
#include "qc/parser.h"
#include "qc/pass.h"
#include "qc/qasm_emitter.h"
#include "qc/router.h"

namespace qc {

Compiler::Compiler(CompilerOptions options) : options_(std::move(options)) {}

Circuit Compiler::compile(const std::string& source) const {
    Lexer lexer(source);
    Parser parser(lexer.tokenize());
    Circuit circuit = parser.parse();

    PassManager passes;
    const bool useBasis = !options_.basisGates.empty();
    if (useBasis) {
        passes.addPass(std::make_unique<Decomposer>(options_.basisGates));
    }
    if (options_.couplingMap) {
        passes.addPass(std::make_unique<Router>(*options_.couplingMap));
        if (useBasis) {
            passes.addPass(std::make_unique<Decomposer>(options_.basisGates));
        }
    }
    if (options_.optimize) {
        passes.addPass(std::make_unique<CancelInverses>());
        passes.addPass(std::make_unique<MergeRotations>());
        passes.addPass(std::make_unique<CancelInverses>());
    }
    return passes.run(std::move(circuit));
}

std::string Compiler::compileToQasm(const std::string& source) const {
    return QasmEmitter().emit(compile(source));
}

}  // namespace qc
