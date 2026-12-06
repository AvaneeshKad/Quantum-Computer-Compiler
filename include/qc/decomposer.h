/*
PSEUDOCODE
- Real hardware only knows a small set of gates (the basis gates).
- The Decomposer is given that set.
- It goes through the circuit gate by gate:
    - if the gate is already in the set, keep it
    - if not, replace it with a short list of gates that are
      (for example SWAP becomes three CX gates)
- decompose is the private helper that does the rewriting for one gate.
- An empty set means skip this step.
*/

#pragma once

#include <string_view>
#include <unordered_set>
#include <vector>

#include "pass.h"

namespace qc {

class Decomposer : public Pass {
public:
    explicit Decomposer(std::unordered_set<GateType> basisGates);

    std::string_view name() const override;
    Circuit run(const Circuit& input) override;

private:
    std::vector<Gate> decompose(const Gate& gate) const;

    std::unordered_set<GateType> basisGates_;
};

}  // namespace qc
