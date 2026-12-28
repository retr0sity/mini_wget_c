#!/bin/bash
# Runs the same checks as GitHub on this computer. Needs Linux (WSL works too).
cd "$(dirname "$0")/.."
failed=()

node ci/check-repo.js || failed+=('repository check')
make || failed+=('Build')
make -f tests/Makefile || failed+=('Tests')

if [ ${#failed[@]} -gt 0 ]; then printf 'FAILED: %s\n' "${failed[@]}"; exit 1; fi
echo 'Everything passed'
