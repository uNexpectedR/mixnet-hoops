#!/usr/bin/env bash
# Compiles the courts' shaders into ui/qml/*.frag.qsb. Run it after changing one of them.
# QSB: path to qsb, Qt's shader tool (default: from Nix).
set -euo pipefail
cd "$(dirname "$0")"

NIXPKGS=github:NixOS/nixpkgs/e9f00bd893984bc8ce46c895c3bf7cac95331127
QSB=${QSB:-$(nix build --no-link --print-out-paths "$NIXPKGS#qt6.qtshadertools")/bin/qsb}

pids=()
for shader in scene play mood pulse; do
    "$QSB" --glsl "300 es,150" --hlsl 50 --msl 12 -o "../ui/qml/$shader.frag.qsb" "$shader.frag" &
    pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
ls -la ../ui/qml/*.frag.qsb
