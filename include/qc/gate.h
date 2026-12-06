/*
PSEUDOCODE
- GateType is the list of every operation we know:
    - one qubit, no angle (I, X, Y, Z, H, S, Sdg, T, Tdg)
    - one qubit with angles (RX, RY, RZ, U1, U2, U3)
    - two or three qubits (CX, CZ, Swap, CCX)
    - not real gates (Measure, Barrier)
- A Gate = its type
    + the qubits it touches (order matters: for CX it is control, then target)
    + its angles in radians (U3 has three, H has none)
    + the classical bit that gets the result (only used by Measure).
- Helper functions:
    - gate type to name, and name back to gate type (unknown name gives nothing)
    - how many qubits a gate needs (Barrier takes any number, so no fixed answer)
    - how many angles a gate needs
    - turn a gate into text for printing
*/

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace qc {

enum class GateType {
    I, X, Y, Z, H, S, Sdg, T, Tdg,
    RX, RY, RZ, U1, U2, U3,
    CX, CZ, Swap, CCX,
    Measure, Barrier
};

struct Gate {
    GateType type = GateType::I;
    std::vector<std::size_t> qubits;
    std::vector<double> params;
    std::optional<std::size_t> clbit;
};

std::string_view gateName(GateType type);
std::optional<GateType> gateFromName(std::string_view name);

std::optional<std::size_t> qubitCount(GateType type);
std::size_t paramCount(GateType type);

std::string toString(const Gate& gate);

}  // namespace qc
