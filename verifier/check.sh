#!/usr/bin/env bash
# Builds the checker and compares it with the game itself: recorded games, changed ones and junk must come out the same
# from the .wasm and from the program. Needs Nix; Node comes from it, too, unless it is there.
set -euo pipefail
cd "$(dirname "$0")/.."
export OUT=${OUT:-$PWD/verifier/out}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
NODE=$(command -v node || true)
[ -n "$NODE" ] ||
    NODE=$(nix build --no-link --print-out-paths github:NixOS/nixpkgs/e9f00bd893984bc8ce46c895c3bf7cac95331127#nodejs)/bin/node

ONLY=ranked WRITE_VECTORS=$TMP/games.json core/test/run.sh
verifier/build.sh
"$NODE" core/wasm/compare.js "$OUT/mixnet-hoops-verifier.wasm" "$OUT/mixnet-hoops-verify-native" "$TMP/games.json"
