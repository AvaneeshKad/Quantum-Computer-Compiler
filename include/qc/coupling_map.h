/*
PSEUDOCODE
- On real chips, only some pairs of qubits are wired together.
- A CouplingMap is that wiring diagram: a list of which qubit touches which.
- Connections work both ways.
- Build one from a number of qubits plus a list of connected pairs.
- linear(n) is a quick way to build a straight line 0 - 1 - 2 - ... - n-1.
- Questions you can ask:
    - how many qubits
    - are these two qubits connected
    - what is the shortest route between two qubits
      (includes both ends, empty if there is no route)
- Inside, each qubit keeps a list of its neighbours.
*/

#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace qc {

class CouplingMap {
public:
    CouplingMap(std::size_t numQubits,
                const std::vector<std::pair<std::size_t, std::size_t>>& edges);

    static CouplingMap linear(std::size_t numQubits);

    std::size_t numQubits() const noexcept;
    bool areConnected(std::size_t a, std::size_t b) const;
    std::vector<std::size_t> shortestPath(std::size_t from, std::size_t to) const;

private:
    std::vector<std::vector<std::size_t>> neighbors_;
};

}  // namespace qc
