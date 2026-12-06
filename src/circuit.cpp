/*
PSEUDOCODE
- The constructor just stores how many qubits and classical bits exist.
- addGate checks the gate before storing it, and throws if:
    - it has the wrong number of qubits (barrier needs at least one)
    - it has the wrong number of angles
    - a qubit number is too big
    - the same qubit appears twice
    - it is a measure without a valid classical bit
    - it is not a measure but has a classical bit
- The small getters return the stored numbers or the gate list.
- depth works like a staircase:
    - every qubit and classical bit keeps its own "level", starting at 0
    - a gate sits one level above the highest level among the things it touches
    - then it lifts all of those things to its level
    - a barrier lines things up but does not add a level
    - the answer is the highest level reached
*/

#include "qc/circuit.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace qc {

Circuit::Circuit(std::size_t numQubits, std::size_t numClbits)
    : numQubits_(numQubits), numClbits_(numClbits) {}

void Circuit::addGate(Gate gate) {
    const std::string name(gateName(gate.type));
    const std::optional<std::size_t> expected = qubitCount(gate.type);

    if (expected) {
        if (gate.qubits.size() != *expected) {
            throw std::invalid_argument("gate " + name + " needs " +
                                        std::to_string(*expected) + " qubit(s)");
        }
    } else if (gate.qubits.empty()) {
        throw std::invalid_argument("gate " + name + " needs at least one qubit");
    }

    if (gate.params.size() != paramCount(gate.type)) {
        throw std::invalid_argument("gate " + name + " needs " +
                                    std::to_string(paramCount(gate.type)) + " angle(s)");
    }

    for (std::size_t i = 0; i < gate.qubits.size(); ++i) {
        if (gate.qubits[i] >= numQubits_) {
            throw std::invalid_argument("qubit " + std::to_string(gate.qubits[i]) +
                                        " is out of range");
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (gate.qubits[i] == gate.qubits[j]) {
                throw std::invalid_argument("gate " + name + " uses a qubit twice");
            }
        }
    }

    if (gate.type == GateType::Measure) {
        if (!gate.clbit || *gate.clbit >= numClbits_) {
            throw std::invalid_argument("measure needs a valid classical bit");
        }
    } else if (gate.clbit) {
        throw std::invalid_argument("only measure can have a classical bit");
    }

    gates_.push_back(std::move(gate));
}

std::size_t Circuit::numQubits() const noexcept {
    return numQubits_;
}

std::size_t Circuit::numClbits() const noexcept {
    return numClbits_;
}

std::size_t Circuit::size() const noexcept {
    return gates_.size();
}

std::size_t Circuit::depth() const {
    std::vector<std::size_t> qubitLevel(numQubits_, 0);
    std::vector<std::size_t> clbitLevel(numClbits_, 0);
    std::size_t deepest = 0;

    for (const Gate& gate : gates_) {
        std::size_t level = 0;
        for (std::size_t q : gate.qubits) {
            level = std::max(level, qubitLevel[q]);
        }
        if (gate.clbit) {
            level = std::max(level, clbitLevel[*gate.clbit]);
        }
        if (gate.type != GateType::Barrier) {
            ++level;
        }
        for (std::size_t q : gate.qubits) {
            qubitLevel[q] = level;
        }
        if (gate.clbit) {
            clbitLevel[*gate.clbit] = level;
        }
        deepest = std::max(deepest, level);
    }
    return deepest;
}

const std::vector<Gate>& Circuit::gates() const noexcept {
    return gates_;
}

}  // namespace qc
