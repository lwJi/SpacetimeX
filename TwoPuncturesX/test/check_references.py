"""The checks that hold reference data of this directory to something other
than a run. The testsuite holds the code to the reference data; these hold
the reference data to what the answer must be.

  relabel_y.py      twopunctures-y/ is twopunctures-psin/, relabelled
  check_formula.py  twopunctures-tilted/ has the curvature of the Bowen-York
                    formula in grid coordinates, the angular momentum of its
                    parameter file, and the energy and ADM masses of
                    twopunctures-psin/

Run with `python3 -I check_references.py`, from any directory. The checks
read checked-in files only and need no build. Each is a script of this
directory that exits 0 when it passes; this one runs them all, prints the
output of each under the command that gives it, and exits 0 when every check
passes and 1 when one does not. CI runs it in a job of its own, and
agent_scripts/test.sh after the testsuite.
"""

import subprocess
import sys
from pathlib import Path

# python3 -I puts neither this directory nor the current one on the module
# path, so a check is run by its path and not imported
HERE = Path(__file__).resolve().parent

# Each check: a script of this directory and its arguments
CHECKS = [
    ["relabel_y.py"],
    ["check_formula.py"],
]


def main():
    failed = []
    for check in CHECKS:
        shown = "python3 -I " + " ".join(check)
        print(f"check_references: {shown}", flush=True)
        command = [sys.executable, "-I", str(HERE / check[0]), *check[1:]]
        if subprocess.run(command).returncode != 0:
            failed.append(shown)
    if failed:
        print(f"check_references: FAIL, {len(failed)} of {len(CHECKS)} checks failed:")
        for shown in failed:
            print(f"  {shown}")
        return 1
    print(f"check_references: {len(CHECKS)} of {len(CHECKS)} checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
