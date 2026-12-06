/*
PSEUDOCODE
- Start with every logical qubit on the physical qubit of the same number.
  layout[logical] = physical, and occupant[physical] = logical.
- Fail early if the circuit has more qubits than the chip.
- Go through the gates in order:
    - three or more qubits (except barrier): throw, decompose first
    - two qubits that are wired together: nothing to fix
    - two qubits that are not wired together:
        - find the shortest route between their physical spots
        - swap the first qubit one step along the route, again and again,
          until it sits next to the second one
        - add each swap to the output and update layout and occupant
    - rewrite the gate's qubit numbers with the current layout
      and add it to the output
- Return the output circuit, which is as wide as the chip.
- finalLayout shows where every qubit ended up.
*/

#include "qc/router.h"

#include <stdexcept>
#include <utility>

namespace qc {

Router::Router(CouplingMap couplingMap) : couplingMap_(std::move(couplingMap)) {}

std::string_view Router::name() const {
    return "route";
}

Circuit Router::run(const Circuit& input) {
    const std::size_t width = couplingMap_.numQubits();
    if (input.numQubits() > width) {
        throw std::invalid_argument("the circuit has more qubits than the chip");
    }

    layout_.assign(width, 0);
    std::vector<std::size_t> occupant(width, 0);
    for (std::size_t i = 0; i < width; ++i) {
        layout_[i] = i;
        occupant[i] = i;
    }

    Circuit output(width, input.numClbits());
    for (const Gate& gate : input.gates()) {
        const bool isBarrier = gate.type == GateType::Barrier;
        if (!isBarrier && gate.qubits.size() > 2) {
            throw std::invalid_argument("decompose gates on 3 or more qubits before routing");
        }

        if (!isBarrier && gate.qubits.size() == 2) {
            const std::size_t from = layout_[gate.qubits[0]];
            const std::size_t to = layout_[gate.qubits[1]];
            if (!couplingMap_.areConnected(from, to)) {
                const std::vector<std::size_t> path = couplingMap_.shortestPath(from, to);
                if (path.empty()) {
                    throw std::invalid_argument("no route between the two qubits");
                }
                for (std::size_t i = 0; i + 2 < path.size(); ++i) {
                    Gate swapGate;
                    swapGate.type = GateType::Swap;
                    swapGate.qubits = {path[i], path[i + 1]};
                    output.addGate(std::move(swapGate));

                    const std::size_t first = occupant[path[i]];
                    const std::size_t second = occupant[path[i + 1]];
                    std::swap(occupant[path[i]], occupant[path[i + 1]]);
                    layout_[first] = path[i + 1];
                    layout_[second] = path[i];
                }
            }
        }

        Gate routed = gate;
        for (std::size_t& qubit : routed.qubits) {
            qubit = layout_[qubit];
        }
        output.addGate(std::move(routed));
    }
    return output;
}

const std::vector<std::size_t>& Router::finalLayout() const noexcept {
    return layout_;
}

}  // namespace qc
