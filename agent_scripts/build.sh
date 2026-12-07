#!/bin/bash

if [ -z "${CACTUSX:-}" ]; then
  echo "✗ missing required env var: CACTUSX (the Cactus tree with this repo symlinked at arrangements/SpacetimeX)" >&2
  exit 1
fi

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"

# The build compiles what arrangements/SpacetimeX points at. From another
# checkout of this repository, a worktree say, it would compile the wrong
# sources and report success.
built="$(cd "$CACTUSX/arrangements/SpacetimeX" 2>/dev/null && pwd -P)"
if [ "$built" != "$repo" ]; then
  echo "✗ $CACTUSX/arrangements/SpacetimeX is ${built:-missing}, not this checkout ($repo)" >&2
  exit 1
fi

cfg="${ETKCFG:-${ETKGUIDE:+$ETKGUIDE/macos.cfg}}"
thornlist="${ETKTHORNLIST:-${ETKGUIDE:+$ETKGUIDE/../ThornList/spacetimex.th}}"
if [ -z "$cfg" ] || [ -z "$thornlist" ]; then
  echo "✗ missing required env vars: set ETKGUIDE or ETKCFG+ETKTHORNLIST" >&2
  exit 1
fi

# Compile-ETK builds a configuration that exists, and makes one only with
# --fresh. Making one asks for confirmation, which the "yes" on stdin answers.
# PROMPT=no would answer it too, but then make goes on to build with `options`
# still set, and the CST reads the option list again without expanding
# ${ETKPATH} (ProcessConfiguration.pl, ParseOptionsFile in CSTUtils.pl).
fresh=
[ -d "$CACTUSX/configs/spacetimex" ] || fresh=--fresh

log="$CACTUSX/last-build-spacetimex.log"
if (
  cd "$CACTUSX" &&
  echo yes | Compile-ETK $fresh -e spacetimex -j8 \
    -c "$cfg" \
    -t "$thornlist"
) > "$log" 2>&1; then
  echo "✓ build $CACTUSX/exe/cactus_spacetimex"
else
  echo "--- first error lines ---"
  grep -n -m 12 -E 'error:|\*\*\* \[' "$log" || echo "(no obvious error lines)"
  echo "--- last 40 lines ---"
  tail -40 "$log"
  echo "✗ build failed — full log: $log, build dir: $CACTUSX/configs/spacetimex" >&2
  exit 1
fi
