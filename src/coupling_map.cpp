/*
PSEUDOCODE
- Store, for every qubit, the list of qubits it is wired to.
- Constructor: make an empty list per qubit, then for every pair (a, b)
  check both numbers exist and record the link in both directions
  (skip a link that is already there).
- linear(n): link 0-1, 1-2, 2-3, ... up to n-1.
- areConnected: is b in the list of a.
- shortestPath uses breadth-first search:
    - start at "from" and visit the neighbours first, then their neighbours,
      and so on
    - remember who each qubit was reached from
    - when "to" is reached, walk back through those links to build the route
      and flip it so it runs from start to end
    - if "to" is never reached, return an empty list
*/

#include "qc/coupling_map.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>

namespace qc {

CouplingMap::CouplingMap(std::size_t numQubits,
                         const std::vector<std::pair<std::size_t, std::size_t>>& edges)
    : neighbors_(numQubits) {
    for (const auto& [a, b] : edges) {
        if (a >= numQubits || b >= numQubits || a == b) {
            throw std::invalid_argument("bad connection in the coupling map");
        }
        if (!areConnected(a, b)) {
            neighbors_[a].push_back(b);
            neighbors_[b].push_back(a);
        }
    }
}

CouplingMap CouplingMap::linear(std::size_t numQubits) {
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    for (std::size_t i = 0; i + 1 < numQubits; ++i) {
        edges.emplace_back(i, i + 1);
    }
    return CouplingMap(numQubits, edges);
}

std::size_t CouplingMap::numQubits() const noexcept {
    return neighbors_.size();
}

bool CouplingMap::areConnected(std::size_t a, std::size_t b) const {
    if (a >= neighbors_.size() || b >= neighbors_.size()) {
        return false;
    }
    return std::find(neighbors_[a].begin(), neighbors_[a].end(), b) != neighbors_[a].end();
}

std::vector<std::size_t> CouplingMap::shortestPath(std::size_t from, std::size_t to) const {
    if (from >= neighbors_.size() || to >= neighbors_.size()) {
        return {};
    }
    constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> cameFrom(neighbors_.size(), kNone);
    std::vector<bool> visited(neighbors_.size(), false);
    std::queue<std::size_t> waiting;

    visited[from] = true;
    waiting.push(from);
    while (!waiting.empty() && !visited[to]) {
        const std::size_t current = waiting.front();
        waiting.pop();
        for (std::size_t next : neighbors_[current]) {
            if (!visited[next]) {
                visited[next] = true;
                cameFrom[next] = current;
                waiting.push(next);
            }
        }
    }

    if (!visited[to]) {
        return {};
    }
    std::vector<std::size_t> path;
    for (std::size_t at = to; at != kNone; at = cameFrom[at]) {
        path.push_back(at);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

}  // namespace qc
