/*
PSEUDOCODE
- A Circuit is the compiler's main data: the whole program as a list of gates.
- It remembers how many qubits and classical bits exist.
- Qubits and bits are numbered from 0, across all registers together.
- addGate adds one gate to the end, but refuses a bad one:
    - wrong number of qubits or angles
    - the same qubit used twice in one gate
    - a qubit or bit number that is out of range
- Questions you can ask a circuit:
    - how many qubits, how many classical bits
    - how many gates (size)
    - how many steps deep it is if independent gates run together (depth)
    - give me the list of gates, read only
*/

#pragma once

#include <cstddef>
#include <vector>

#include "gate.h"

namespace qc {

class Circuit {
public:
    Circuit() = default;
    Circuit(std::size_t numQubits, std::size_t numClbits);

    void addGate(Gate gate);

    std::size_t numQubits() const noexcept;
    std::size_t numClbits() const noexcept;
    std::size_t size() const noexcept;
    std::size_t depth() const;
    const std::vector<Gate>& gates() const noexcept;

private:
    std::size_t numQubits_ = 0;
    std::size_t numClbits_ = 0;
    std::vector<Gate> gates_;
};

}  // namespace qc
