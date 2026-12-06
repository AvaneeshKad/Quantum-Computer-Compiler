# Quantum Computer Compiler

A small quantum circuit compiler written in C++20. It reads OpenQASM 2.0, optimizes the circuit, and writes OpenQASM 2.0 back out.

## How it works

```
QASM text -> Lexer -> Tokens -> Parser -> Circuit -> Passes -> QASM Emitter -> QASM text
```

| Stage | File | Job |
|---|---|---|
| Lexer | `src/lexer.cpp` | splits text into tokens |
| Parser | `src/parser.cpp` | builds a `Circuit`, reports errors with line and column |
| Circuit | `src/circuit.cpp` | list of gates, checks every gate on insert, computes depth |
| Optimizer | `src/optimizer.cpp` | cancels inverse gates, merges rotations |
| Decomposer | `src/decomposer.cpp` | rewrites gates into a hardware basis set |
| Router | `src/router.cpp` | inserts SWAPs so two-qubit gates fit a chip's wiring |
| Emitter | `src/qasm_emitter.cpp` | writes the circuit back as QASM |

Supported gates: `id x y z h s sdg t tdg rx ry rz u1 u2 u3 cx cz swap ccx measure barrier`.
Angles can be expressions such as `pi/2 + pi/4`. A whole register can be used as an argument (`h q;`).

## Build and run

```
cmake -S . -B build
cmake --build build
./build/qc_tests
./build/qc examples/redundant.qasm
```

`qc` prints the optimized QASM to stdout and gate and depth counts to stderr.

## Results

Run `python tools/benchmark.py` (needs `pip install -r requirements.txt`). It compiles every file in `examples/` and checks with Qiskit that the optimized circuit has the same final quantum state as the original.

| Example | Gates before | Gates after | Depth before | Depth after | Same result? |
|---|---|---|---|---|---|
| bell | 2 | 2 | 2 | 2 | yes |
| ghz | 5 | 5 | 5 | 5 | yes |
| layers | 25 | 17 | 10 | 6 | yes |
| redundant | 17 | 3 | 9 | 3 | yes |
| rotations | 13 | 5 | 8 | 4 | yes |

Bell and GHZ have nothing to remove, so they stay the same. The other circuits contain redundant gates on purpose.

## Not supported yet

- user-defined `gate` blocks
- math functions such as `sin()` inside angles
- `if` statements and `reset`
