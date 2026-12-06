/*
PSEUDOCODE
- addPass puts a pass at the end of the list.
- run takes the circuit and sends it through every pass in order.
  The output of one pass is the input of the next.
- The final circuit is returned.
*/

#include "qc/pass.h"

#include <utility>

namespace qc {

void PassManager::addPass(std::unique_ptr<Pass> pass) {
    passes_.push_back(std::move(pass));
}

Circuit PassManager::run(Circuit circuit) {
    for (const std::unique_ptr<Pass>& pass : passes_) {
        circuit = pass->run(circuit);
    }
    return circuit;
}

}  // namespace qc
