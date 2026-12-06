/*
PSEUDOCODE
- The Compiler is the front door that runs every stage in order:
    1. Lexer: text to tokens
    2. Parser: tokens to Circuit
    3. Passes: decompose, route, optimize, only the ones you turned on
    4. QasmEmitter: Circuit back to text
- CompilerOptions are the switches:
    - basisGates: the gates the hardware knows (empty means skip decomposing)
    - couplingMap: the chip wiring (not set means skip routing)
    - optimize: true by default, runs the optimizer passes
- Two ways to call it:
    - compile gives back the final Circuit
    - compileToQasm gives back the final QASM text
*/

#pragma once

#include <optional>
#include <string>
#include <unordered_set>

#include "circuit.h"
#include "coupling_map.h"
#include "gate.h"

namespace qc {

struct CompilerOptions {
    std::unordered_set<GateType> basisGates;
    std::optional<CouplingMap> couplingMap;
    bool optimize = true;
};

class Compiler {
public:
    explicit Compiler(CompilerOptions options = {});

    Circuit compile(const std::string& source) const;
    std::string compileToQasm(const std::string& source) const;

private:
    CompilerOptions options_;
};

}  // namespace qc
