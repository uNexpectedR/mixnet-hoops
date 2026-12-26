#!/usr/bin/env bash
# Builds the ranked game's checker from the game's own rules: out/mixnet-hoops-verifier.wasm, and the same as a program.
# core/wasm is gamekit's kit for it; its compiler comes from a fixed nixpkgs, so the .wasm is the same everywhere.
set -euo pipefail
cd "$(dirname "$0")/.."
export NAME=mixnet-hoops OUT=${OUT:-$PWD/verifier/out}
mkdir -p "$OUT"

# The kit takes no paths with spaces: a link without any leads here.
LINK=$(mktemp -d)
trap 'rm -f "$LINK/game"; rmdir "$LINK"' EXIT
ln -s "$PWD" "$LINK/game"
GAME=$LINK/game
export GAME_INC=$GAME/core/src
export GAME_SRC="$GAME/core/src/flight.cpp $GAME/core/src/ranked.cpp $GAME/verifier/spec_entry.cpp"
"$GAME/core/wasm/build.sh"
