/*
PSEUDOCODE
- Keep one table with a row per gate: its type, its name, how many qubits
  it needs, and how many angles it needs.
- Every question about a gate is a lookup in that table:
    - gateName: find the row by type, return the name
    - gateFromName: find the row by name, return the type (or nothing)
    - qubitCount and paramCount: find the row, return the number
- toString writes a gate the way QASM would, without the final semicolon:
    - the name
    - angles in brackets if there are any, like rz(1.5708)
    - the qubits, like q[0], q[1]
    - for measure, an arrow and the classical bit, like -> c[0]
*/

#include "qc/gate.h"

#include <array>
#include <sstream>
#include <stdexcept>

namespace qc {

namespace {

struct GateInfo {
    GateType type;
    std::string_view name;
    std::optional<std::size_t> qubits;
    std::size_t params;
};

const std::array<GateInfo, 21> kGateTable{{
    {GateType::I, "id", 1, 0},
    {GateType::X, "x", 1, 0},
    {GateType::Y, "y", 1, 0},
    {GateType::Z, "z", 1, 0},
    {GateType::H, "h", 1, 0},
    {GateType::S, "s", 1, 0},
    {GateType::Sdg, "sdg", 1, 0},
    {GateType::T, "t", 1, 0},
    {GateType::Tdg, "tdg", 1, 0},
    {GateType::RX, "rx", 1, 1},
    {GateType::RY, "ry", 1, 1},
    {GateType::RZ, "rz", 1, 1},
    {GateType::U1, "u1", 1, 1},
    {GateType::U2, "u2", 1, 2},
    {GateType::U3, "u3", 1, 3},
    {GateType::CX, "cx", 2, 0},
    {GateType::CZ, "cz", 2, 0},
    {GateType::Swap, "swap", 2, 0},
    {GateType::CCX, "ccx", 3, 0},
    {GateType::Measure, "measure", 1, 0},
    {GateType::Barrier, "barrier", std::nullopt, 0},
}};

const GateInfo& infoFor(GateType type) {
    for (const GateInfo& row : kGateTable) {
        if (row.type == type) {
            return row;
        }
    }
    throw std::invalid_argument("unknown gate type");
}

}  // namespace

std::string_view gateName(GateType type) {
    return infoFor(type).name;
}

std::optional<GateType> gateFromName(std::string_view name) {
    for (const GateInfo& row : kGateTable) {
        if (row.name == name) {
            return row.type;
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> qubitCount(GateType type) {
    return infoFor(type).qubits;
}

std::size_t paramCount(GateType type) {
    return infoFor(type).params;
}

std::string toString(const Gate& gate) {
    std::ostringstream out;
    out.precision(15);
    out << gateName(gate.type);
    if (!gate.params.empty()) {
        out << '(';
        for (std::size_t i = 0; i < gate.params.size(); ++i) {
            if (i > 0) {
                out << ", ";
            }
            out << gate.params[i];
        }
        out << ')';
    }
    for (std::size_t i = 0; i < gate.qubits.size(); ++i) {
        out << (i == 0 ? " " : ", ") << "q[" << gate.qubits[i] << ']';
    }
    if (gate.clbit) {
        out << " -> c[" << *gate.clbit << ']';
    }
    return out.str();
}

}  // namespace qc
