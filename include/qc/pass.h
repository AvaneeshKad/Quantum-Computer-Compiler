/*
PSEUDOCODE
- A Pass is one step that takes a Circuit and gives back a changed Circuit.
- Every pass has a name and a run function. This base class only describes
  the shape, real passes fill it in.
- The PassManager holds a list of passes.
    - addPass puts a pass at the end of the list
    - run feeds the circuit through each pass in the order they were added
      and returns the final circuit
- Because every pass looks the same, passes can be added, removed or
  reordered without touching other code.
*/

#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include "circuit.h"

namespace qc {

class Pass {
public:
    virtual ~Pass() = default;

    virtual std::string_view name() const = 0;
    virtual Circuit run(const Circuit& input) = 0;
};

class PassManager {
public:
    void addPass(std::unique_ptr<Pass> pass);
    Circuit run(Circuit circuit);

private:
    std::vector<std::unique_ptr<Pass>> passes_;
};

}  // namespace qc
