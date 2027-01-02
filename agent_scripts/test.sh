#!/bin/bash

if [ -z "${CACTUSX:-}" ]; then
  echo "✗ missing required env var: CACTUSX (the Cactus tree with this repo symlinked at arrangements/SpacetimeX)" >&2
  exit 1
fi

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"

log="$CACTUSX/last-test-spacetimex.log"
summary="$CACTUSX/TEST/spacetimex/summary.log"

# The testsuite holds the code to the reference data. The checks of
# TwoPuncturesX/test/check_references.py hold reference data to something
# other than a run; they read checked-in files and need no build. So every
# way out of the testsuite below goes through them: they run whether it
# passed or not, and one that fails fails this script.
finish() {
  local out
  if out=$(python3 -I "$repo/TwoPuncturesX/test/check_references.py" 2>&1); then
    echo "✓ references ($(printf '%s\n' "$out" | tail -1))"
    exit "$1"
  fi
  printf '%s\n' "$out"
  echo "✗ references failed — python3 -I TwoPuncturesX/test/check_references.py" >&2
  exit 1
}

# PROMPT=no makes RunTest.pl take the default answer for every prompt,
# so the testsuite runs non-interactively regardless of TTY
if ! (
  cd "$CACTUSX" &&
  make spacetimex-testsuite PROMPT=no
) > "$log" 2>&1; then
  echo "--- last 40 lines ---"
  tail -40 "$log"
  echo "✗ testsuite run failed — full log: $log" >&2
  finish 1
fi

if [ -f "$summary" ] && grep -Eq 'Number failed *-> *0' "$summary"; then
  bash "$repo/Z4cowGPU/test/check_rhs_blocks.sh" \
    "$CACTUSX/TEST/spacetimex/Z4cowGPU/qc0-SC-o8-blocks.log" || finish 1
  echo "✓ test ($(awk '/Number of tests passed/{print $NF}' "$summary") passed)"
  finish 0
fi

# List failed tests as Thorn/test from the "Tests failed:" section
failed=$(awk '/Tests failed:/{f=1;next} f && /^=+/{exit} f && NF {gsub(/[()]/,""); print $3 "/" $1}' "$summary" 2>/dev/null)
if [ -z "$failed" ]; then
  echo "--- last 40 lines ---"
  tail -40 "$log"
  echo "✗ test failed (could not parse $summary) — full log: $log" >&2
  finish 1
fi

n=$(printf '%s\n' "$failed" | grep -c .)
echo "✗ test: $n failed"
printf '%s\n' "$failed" | head -20
[ "$n" -gt 20 ] && echo "... and $((n - 20)) more (see $summary)"

# Bounded excerpts for the first few failures; read the full per-test
# logs at $CACTUSX/TEST/spacetimex/<Thorn>/<test>.log for more
printf '%s\n' "$failed" | head -3 | while IFS=/ read -r thorn test; do
  tlog="$CACTUSX/TEST/spacetimex/$thorn/$test.log"
  diffs="$CACTUSX/TEST/spacetimex/$thorn/$test.diffs"
  echo "--- $tlog (last 20 lines) ---"
  tail -20 "$tlog" 2>/dev/null || echo "(missing)"
  if [ -s "$diffs" ]; then
    echo "--- $diffs (first 15 lines) ---"
    head -15 "$diffs"
  fi
done

echo "✗ test failed — per-test logs: \$CACTUSX/TEST/spacetimex/<Thorn>/<test>.log, run log: $log" >&2
finish 1
