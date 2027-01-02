#!/bin/bash

# The host accepts every box in qc0-SC-o8-blocks. Its reference data come
# from the stored RHS, so the numerical test also passes on a fallback.
log=${1:?expected the qc0-SC-o8-blocks log}
if ! grep -Fq 'Z4cowGPU_RHS is using the rhs_in_blocks kernel' "$log"; then
  echo "No blocks kernel reported in $log" >&2
  exit 1
fi
if grep -Fq 'takes the stored path' "$log"; then
  echo "Unexpected stored RHS fallback in $log" >&2
  exit 1
fi
