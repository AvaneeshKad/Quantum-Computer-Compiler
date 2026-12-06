/*
PSEUDOCODE
- The Router fixes circuits for chips where not every qubit pair is wired.
- It is given a CouplingMap.
- It goes through the gates in order:
    - a one-qubit gate is fine, keep it
    - a two-qubit gate on connected qubits is fine, keep it
    - a two-qubit gate on far apart qubits: insert SWAP gates to walk the
      qubits next to each other along the shortest path, then do the gate
- Swapping moves logical qubits to different physical places, so the router
  tracks a layout: layout[logical] = physical qubit.
- finalLayout tells you where each qubit ended up after the last run.
- Gates on three or more qubits must be decomposed first.
*/

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "coupling_map.h"
#include "pass.h"

namespace qc {

class Router : public Pass {
public:
    explicit Router(CouplingMap couplingMap);

    std::string_view name() const override;
    Circuit run(const Circuit& input) override;

    const std::vector<std::size_t>& finalLayout() const noexcept;

private:
    CouplingMap couplingMap_;
    std::vector<std::size_t> layout_;
};

}  // namespace qc
