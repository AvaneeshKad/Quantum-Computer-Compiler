/*
PSEUDOCODE
- Two passes that make a circuit smaller without changing what it does.
- CancelInverses:
    - look for two gates in a row on the same qubits that undo each other
      (H then H, X then X, CX then CX)
    - remove both
    - repeat until nothing more cancels, since removing a pair can
      bring a new pair together
- MergeRotations:
    - look for two rotations in a row about the same axis on the same qubit
      (RZ(a) then RZ(b))
    - replace them with one rotation of a + b
    - drop the rotation if the angle becomes 0
- Fewer gates means a faster, less noisy circuit. Compare gate counts
  before and after for the benchmark.
*/

#pragma once

#include <string_view>

#include "pass.h"

namespace qc {

class CancelInverses : public Pass {
public:
    std::string_view name() const override;
    Circuit run(const Circuit& input) override;
};

class MergeRotations : public Pass {
public:
    std::string_view name() const override;
    Circuit run(const Circuit& input) override;
};

}  // namespace qc
