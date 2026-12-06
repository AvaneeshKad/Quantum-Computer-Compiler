"""
PSEUDOCODE
- Find the compiled qc program and the folder of example circuits.
- For every .qasm example:
    - run qc on it, and read the gate and depth numbers it prints to stderr
    - read the optimized QASM it prints to stdout
    - if Qiskit is installed, check the original and optimized circuits
      do the same thing: compare their final quantum states
      (ignoring a global phase, which cannot be measured)
- Print one table: gates before and after, depth before and after,
  and whether the check passed.
- Exit with 1 if any circuit gave a different result.
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
QC = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "qc"
EXAMPLES = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "examples"

try:
    from qiskit import qasm2
    from qiskit.quantum_info import Statevector
    HAVE_QISKIT = True
except ImportError:
    HAVE_QISKIT = False


def same_result(original_text, optimized_text):
    if not HAVE_QISKIT:
        return "n/a"
    try:
        original = qasm2.loads(original_text, custom_instructions=qasm2.LEGACY_CUSTOM_INSTRUCTIONS).remove_final_measurements(inplace=False)
        optimized = qasm2.loads(optimized_text, custom_instructions=qasm2.LEGACY_CUSTOM_INSTRUCTIONS).remove_final_measurements(inplace=False)
        original.data = [i for i in original.data if i.operation.name != "barrier"]
        optimized.data = [i for i in optimized.data if i.operation.name != "barrier"]
        return "yes" if Statevector(original).equiv(Statevector(optimized)) else "NO"
    except Exception as error:
        return "error: " + str(error)[:40]


def main():
    rows = []
    failed = False
    for path in sorted(EXAMPLES.glob("*.qasm")):
        result = subprocess.run([str(QC), str(path)], capture_output=True, text=True)
        if result.returncode != 0:
            rows.append((path.stem, "-", "-", "-", "-", result.stderr.strip()))
            failed = True
            continue
        gates = re.search(r"gates: (\d+) -> (\d+)", result.stderr)
        depth = re.search(r"depth: (\d+) -> (\d+)", result.stderr)
        verdict = same_result(path.read_text(), result.stdout)
        failed = failed or verdict == "NO" or verdict.startswith("error")
        rows.append((path.stem, gates[1], gates[2], depth[1], depth[2], verdict))

    print("| Example | Gates before | Gates after | Depth before | Depth after | Same result? |")
    print("|---|---|---|---|---|---|")
    for row in rows:
        print("| " + " | ".join(row) + " |")
    return 1 if failed else 0


sys.exit(main())
