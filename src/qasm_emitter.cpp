/*
PSEUDOCODE
- Write the header lines: OPENQASM 2.0; and include "qelib1.inc";
- Write the qreg line if there are qubits, and the creg line if there are
  classical bits.
- Write each gate as its text form followed by a semicolon.
- One version writes into any output stream.
- The other version writes into a string stream and returns the text.
*/

#include "qc/qasm_emitter.h"

#include <sstream>

namespace qc {

void QasmEmitter::emit(const Circuit& circuit, std::ostream& out) const {
    out << "OPENQASM 2.0;\n";
    out << "include \"qelib1.inc\";\n";
    if (circuit.numQubits() > 0) {
        out << "qreg q[" << circuit.numQubits() << "];\n";
    }
    if (circuit.numClbits() > 0) {
        out << "creg c[" << circuit.numClbits() << "];\n";
    }
    for (const Gate& gate : circuit.gates()) {
        out << toString(gate) << ";\n";
    }
}

std::string QasmEmitter::emit(const Circuit& circuit) const {
    std::ostringstream out;
    emit(circuit, out);
    return out.str();
}

}  // namespace qc
