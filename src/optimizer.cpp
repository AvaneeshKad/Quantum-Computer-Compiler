/*
PSEUDOCODE
- Shared helper: find the most recent kept gate that touches any of the
  qubits of the new gate. If nothing sits in between on those qubits,
  that gate is "right next to" the new one.
- CancelInverses:
    - go through the gates one by one, building a new list
    - find the gate right next to the new one
    - if it is the exact undo of the new gate on the same qubits
      (H H, X X, Y Y, Z Z, CX CX, CZ CZ, SWAP SWAP, CCX CCX, S Sdg, T Tdg),
      remove it and skip the new gate
    - otherwise keep the new gate
    - removing a pair can make two other gates meet, and they get checked
      too because the search always looks at what is left
- MergeRotations:
    - go through the gates one by one, building a new list
    - for RX, RY, RZ and U1 on one qubit, find the gate right next to it
    - if it is the same kind of rotation, add the two angles into one gate
    - if the angles add up to exactly zero, remove the gate
    - otherwise keep the new gate
- Both passes build a fresh circuit with the same number of qubits and bits.
*/

#include "qc/optimizer.h"

#include <algorithm>
#include <optional>
#include <utility>

namespace qc {

namespace {

std::optional<std::size_t> findNeighbour(const std::vector<Gate>& kept, const Gate& gate) {
    for (std::size_t i = kept.size(); i > 0; --i) {
        const Gate& candidate = kept[i - 1];
        for (std::size_t q : gate.qubits) {
            if (std::find(candidate.qubits.begin(), candidate.qubits.end(), q) !=
                candidate.qubits.end()) {
                return i - 1;
            }
        }
    }
    return std::nullopt;
}

bool isSelfInverse(GateType type) {
    switch (type) {
        case GateType::H:
        case GateType::X:
        case GateType::Y:
        case GateType::Z:
        case GateType::CX:
        case GateType::CZ:
        case GateType::Swap:
        case GateType::CCX:
            return true;
        default:
            return false;
    }
}

bool areInverses(GateType a, GateType b) {
    if (a == b) {
        return isSelfInverse(a);
    }
    return (a == GateType::S && b == GateType::Sdg) || (a == GateType::Sdg && b == GateType::S) ||
           (a == GateType::T && b == GateType::Tdg) || (a == GateType::Tdg && b == GateType::T);
}

bool sameQubits(const Gate& a, const Gate& b) {
    if (a.qubits == b.qubits) {
        return true;
    }
    const bool order_free = a.type == GateType::CZ || a.type == GateType::Swap;
    if (!order_free || a.qubits.size() != 2) {
        return false;
    }
    return a.qubits[0] == b.qubits[1] && a.qubits[1] == b.qubits[0];
}

bool isMergeable(GateType type) {
    return type == GateType::RX || type == GateType::RY || type == GateType::RZ ||
           type == GateType::U1;
}

Circuit rebuild(const Circuit& input, std::vector<Gate> gates) {
    Circuit output(input.numQubits(), input.numClbits());
    for (Gate& gate : gates) {
        output.addGate(std::move(gate));
    }
    return output;
}

}  // namespace

std::string_view CancelInverses::name() const {
    return "cancel-inverses";
}

Circuit CancelInverses::run(const Circuit& input) {
    std::vector<Gate> kept;
    for (const Gate& gate : input.gates()) {
        const std::optional<std::size_t> neighbour = findNeighbour(kept, gate);
        if (neighbour) {
            const Gate& other = kept[*neighbour];
            if (areInverses(gate.type, other.type) && sameQubits(gate, other)) {
                kept.erase(kept.begin() + static_cast<std::ptrdiff_t>(*neighbour));
                continue;
            }
        }
        kept.push_back(gate);
    }
    return rebuild(input, std::move(kept));
}

std::string_view MergeRotations::name() const {
    return "merge-rotations";
}

Circuit MergeRotations::run(const Circuit& input) {
    std::vector<Gate> kept;
    for (const Gate& gate : input.gates()) {
        if (isMergeable(gate.type)) {
            const std::optional<std::size_t> neighbour = findNeighbour(kept, gate);
            if (neighbour && kept[*neighbour].type == gate.type &&
                kept[*neighbour].qubits == gate.qubits) {
                kept[*neighbour].params[0] += gate.params[0];
                if (kept[*neighbour].params[0] == 0.0) {
                    kept.erase(kept.begin() + static_cast<std::ptrdiff_t>(*neighbour));
                }
                continue;
            }
        }
        kept.push_back(gate);
    }
    return rebuild(input, std::move(kept));
}

}  // namespace qc
