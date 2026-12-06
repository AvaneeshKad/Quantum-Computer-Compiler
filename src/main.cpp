/*
PSEUDOCODE
- Read the QASM file named on the command line.
- Compile it twice: once with the optimizer off, once with it on.
- Print the gate count and depth before and after to the error stream.
- Print the optimized QASM to the normal output, so it can be saved
  with a redirect (qc in.qasm > out.qasm).
- A bad input prints "error: line L, column C: message" and exits with 1.
*/

#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "qc/compiler.h"
#include "qc/error.h"
#include "qc/qasm_emitter.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: qc <file.qasm>\n";
        return 2;
    }

    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "cannot open " << argv[1] << '\n';
        return 2;
    }
    const std::string source((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

    try {
        qc::CompilerOptions plain;
        plain.optimize = false;
        const qc::Circuit before = qc::Compiler(plain).compile(source);
        const qc::Circuit after = qc::Compiler().compile(source);

        std::cerr << "gates: " << before.size() << " -> " << after.size() << '\n';
        std::cerr << "depth: " << before.depth() << " -> " << after.depth() << '\n';
        std::cout << qc::QasmEmitter().emit(after);
    } catch (const qc::CompileError& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
