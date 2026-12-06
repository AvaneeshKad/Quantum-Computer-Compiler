/*
PSEUDOCODE
- The Decomposer gets the list of gates the hardware knows (the basis).
- run: go through the gates.
    - an empty basis means do nothing
    - measure and barrier are always kept
    - a gate already in the basis is kept
    - any other gate is replaced by its decomposition
- decompose is applied again to every gate it produces, until everything is
  in the basis. If a gate cannot be built from the basis, it throws.
- One-step rules:
    - id: disappears
    - Z, S, Sdg, T, Tdg, U1: a rotation about Z by a fixed angle.
      Use RZ if the basis has it, else U1, else U3(0, 0, angle).
    - X, Y, H, RX, RY, U2: one U3 gate with the matching angles
    - CZ: H on the target, CX, H on the target
    - SWAP: three CX gates
    - CCX (Toffoli): the standard sequence of H, CX, T and Tdg gates
- Z-rotation rules are only equal up to a global phase, which cannot be
  seen by measuring, so it is safe to ignore.
*/

#include "qc/decomposer.h"

#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>

namespace qc {

namespace {

constexpr double kPi = std::numbers::pi;

Gate makeGate(GateType type, std::vector<std::size_t> qubits, std::vector<double> params = {}) {
    Gate gate;
    gate.type = type;
    gate.qubits = std::move(qubits);
    gate.params = std::move(params);
    return gate;
}

std::vector<Gate> zRotation(const Gate& gate, double angle,
                            const std::unordered_set<GateType>& basis) {
    const std::size_t q = gate.qubits[0];
    if (basis.count(GateType::RZ) > 0) {
        return {makeGate(GateType::RZ, {q}, {angle})};
    }
    if (basis.count(GateType::U1) > 0) {
        return {makeGate(GateType::U1, {q}, {angle})};
    }
    return {makeGate(GateType::U3, {q}, {0.0, 0.0, angle})};
}

std::vector<Gate> oneStep(const Gate& gate, const std::unordered_set<GateType>& basis) {
    const std::vector<std::size_t>& q = gate.qubits;
    switch (gate.type) {
        case GateType::I:
            return {};
        case GateType::Z:
            return zRotation(gate, kPi, basis);
        case GateType::S:
            return zRotation(gate, kPi / 2, basis);
        case GateType::Sdg:
            return zRotation(gate, -kPi / 2, basis);
        case GateType::T:
            return zRotation(gate, kPi / 4, basis);
        case GateType::Tdg:
            return zRotation(gate, -kPi / 4, basis);
        case GateType::RZ:
        case GateType::U1:
            return zRotation(gate, gate.params[0], basis);
        case GateType::X:
            return {makeGate(GateType::U3, {q[0]}, {kPi, 0.0, kPi})};
        case GateType::Y:
            return {makeGate(GateType::U3, {q[0]}, {kPi, kPi / 2, kPi / 2})};
        case GateType::H:
            return {makeGate(GateType::U3, {q[0]}, {kPi / 2, 0.0, kPi})};
        case GateType::RX:
            return {makeGate(GateType::U3, {q[0]}, {gate.params[0], -kPi / 2, kPi / 2})};
        case GateType::RY:
            return {makeGate(GateType::U3, {q[0]}, {gate.params[0], 0.0, 0.0})};
        case GateType::U2:
            return {makeGate(GateType::U3, {q[0]}, {kPi / 2, gate.params[0], gate.params[1]})};
        case GateType::CZ:
            return {makeGate(GateType::H, {q[1]}),
                    makeGate(GateType::CX, {q[0], q[1]}),
                    makeGate(GateType::H, {q[1]})};
        case GateType::Swap:
            return {makeGate(GateType::CX, {q[0], q[1]}),
                    makeGate(GateType::CX, {q[1], q[0]}),
                    makeGate(GateType::CX, {q[0], q[1]})};
        case GateType::CCX:
            return {makeGate(GateType::H, {q[2]}),
                    makeGate(GateType::CX, {q[1], q[2]}),
                    makeGate(GateType::Tdg, {q[2]}),
                    makeGate(GateType::CX, {q[0], q[2]}),
                    makeGate(GateType::T, {q[2]}),
                    makeGate(GateType::CX, {q[1], q[2]}),
                    makeGate(GateType::Tdg, {q[2]}),
                    makeGate(GateType::CX, {q[0], q[2]}),
                    makeGate(GateType::T, {q[1]}),
                    makeGate(GateType::T, {q[2]}),
                    makeGate(GateType::H, {q[2]}),
                    makeGate(GateType::CX, {q[0], q[1]}),
                    makeGate(GateType::T, {q[0]}),
                    makeGate(GateType::Tdg, {q[1]}),
                    makeGate(GateType::CX, {q[0], q[1]})};
        default:
            throw std::runtime_error("cannot build gate " + std::string(gateName(gate.type)) +
                                     " from the basis gates");
    }
}

}  // namespace

Decomposer::Decomposer(std::unordered_set<GateType> basisGates)
    : basisGates_(std::move(basisGates)) {}

std::string_view Decomposer::name() const {
    return "decompose";
}

Circuit Decomposer::run(const Circuit& input) {
    Circuit output(input.numQubits(), input.numClbits());
    for (const Gate& gate : input.gates()) {
        if (basisGates_.empty()) {
            output.addGate(gate);
            continue;
        }
        for (Gate& piece : decompose(gate)) {
            output.addGate(std::move(piece));
        }
    }
    return output;
}

std::vector<Gate> Decomposer::decompose(const Gate& gate) const {
    if (gate.type == GateType::Measure || gate.type == GateType::Barrier ||
        basisGates_.count(gate.type) > 0) {
        return {gate};
    }
    std::vector<Gate> result;
    for (const Gate& step : oneStep(gate, basisGates_)) {
        for (Gate& piece : decompose(step)) {
            result.push_back(std::move(piece));
        }
    }
    return result;
}

}  // namespace qc
