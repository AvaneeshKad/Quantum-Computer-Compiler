/*
PSEUDOCODE
- The QasmEmitter does the reverse of the parser: Circuit back to QASM text.
- It writes the header (OPENQASM 2.0;) and the register declarations.
- Then one line per gate: name, angles in brackets if any, then the qubits.
- Measure lines look like: measure q[0] -> c[0];
- Two ways to use it:
    - write straight into an output stream (a file or the screen)
    - or get the whole text back as a string
*/

#pragma once

#include <ostream>
#include <string>

#include "circuit.h"

namespace qc {

class QasmEmitter {
public:
    void emit(const Circuit& circuit, std::ostream& out) const;
    std::string emit(const Circuit& circuit) const;
};

}  // namespace qc
