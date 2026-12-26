#!/usr/bin/env bash
# Builds and runs all tests side by side: the rules, the sounds, whole games over a pretend internet, the ranked game.
#   ONLY=ranked                                  only the ranked game's rules (verifier/check.sh)
#   SAN=address,undefined                        with sanitizers
#   JSON_INCLUDE, SODIUM_INCLUDE, SODIUM_LIB, CURL_INCLUDE, CURL_LIB
#                                                nlohmann_json, libsodium and curl (default: from Nix, the nixpkgs that
#                                                logos-module-builder 0.3.1 pins)
set -euo pipefail
cd "$(dirname "$0")/.."

NIXPKGS=github:NixOS/nixpkgs/e9f00bd893984bc8ce46c895c3bf7cac95331127
from_nix() { nix build --no-link --print-out-paths "$NIXPKGS#$1" 2>/dev/null | head -1; }
JSON_INCLUDE=${JSON_INCLUDE:-$(from_nix nlohmann_json)/include}
SODIUM_INCLUDE=${SODIUM_INCLUDE:-$(from_nix libsodium.dev)/include}
SODIUM_LIB=${SODIUM_LIB:-$(from_nix libsodium.out)/lib}
CURL_INCLUDE=${CURL_INCLUDE:-$(from_nix curl.dev)/include}
CURL_LIB=${CURL_LIB:-$(from_nix curl.out)/lib}

FLAGS=(-std=c++17 -O2)
[ -z "${SAN:-}" ] || FLAGS=(-std=c++17 -O1 -g "-fsanitize=$SAN")
WARN=(-Wall -Wextra -ffp-contract=off)
AUDIO=()
[ "$(uname)" != Darwin ] || AUDIO=(-framework AudioToolbox)

OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

pids=()
wait_all() {
    for pid in "${pids[@]}"; do wait "$pid"; done
    pids=()
}

# Build
KIT=(-Wno-misleading-indentation -Wno-unused-private-field -Igk -Irt -Itest "-I$JSON_INCLUDE" "-I$SODIUM_INCLUDE"
    "-I$CURL_INCLUDE")
LIBS=("-L$SODIUM_LIB" "-Wl,-rpath,$SODIUM_LIB" -lsodium "-L$CURL_LIB" "-Wl,-rpath,$CURL_LIB" -lcurl -ldl -pthread
    ${AUDIO[@]+"${AUDIO[@]}"})
unit() {
    local name=$1
    shift
    c++ "${FLAGS[@]}" "${WARN[@]}" -Isrc "$@" -o "$OUT/$name" &
    pids+=($!)
}
if [ "${ONLY:-}" != ranked ]; then
    unit rules test/match_test.cpp src/{hoop,dunk,free,match}.cpp
    unit dunk test/dunk_test.cpp src/{hoop,dunk}.cpp
    unit free test/free_test.cpp src/{hoop,dunk,free,match}.cpp
    unit sound test/sound_test.cpp src/{sound,speaker}.cpp -ldl -pthread ${AUDIO[@]+"${AUDIO[@]}"}
fi

RANKED=(test/{ranked_test,ranked_bot,testkit}.cpp src/{hoop,flight,ranked}.cpp
    gk/{record,check,pow,claim,beacon,score,board}.cpp)
GAMES=(src/{hoop,dunk,free,match,play,play_dunk,play_free,sound,speaker}.cpp
    rt/{wire,relay,node,online,discovery,room,pointer}.cpp)
SOLO=(src/{flight,ranked,ranked_play,games}.cpp
    gk/{record,check,pow,claim,beacon,session,host,score,board}.cpp)

objects() {  # what these files become
    local file
    for file in "$@"; do echo "$OUT/$(basename "$file" .cpp).o"; done
}
compile=("${RANKED[@]}")
[ "${ONLY:-}" = ranked ] || compile+=(test/{play,games}_test.cpp "${GAMES[@]}" "${SOLO[@]}")
while read -r file; do
    c++ "${FLAGS[@]}" "${WARN[@]}" -Isrc "${KIT[@]}" -c "$file" -o "$OUT/$(basename "$file" .cpp).o" &
    pids+=($!)
done < <(printf '%s\n' "${compile[@]}" | sort -u)
wait_all

link() {
    local name=$1 list=()
    shift
    while read -r file; do list+=("$file"); done < <(objects "$@")
    c++ "${FLAGS[@]}" "${list[@]}" "${LIBS[@]}" -o "$OUT/$name" &
    pids+=($!)
}
link ranked "${RANKED[@]}"
if [ "${ONLY:-}" != ranked ]; then
    link play test/play_test.cpp "${GAMES[@]}"
    link games test/games_test.cpp "${GAMES[@]}" "${SOLO[@]}"
fi
wait_all

# Run
names=()
run() {
    local name=$1
    shift
    "$@" > "$OUT/$name.txt" 2>&1 &
    pids+=($!)
    names+=("$name")
}
run ranked "$OUT/ranked" "$@"
if [ "${ONLY:-}" != ranked ]; then
    for test in rules dunk free sound; do run "$test" "$OUT/$test"; done
    for part in {0..23}; do run "play$part" "$OUT/play" "$part"; done
    for part in {0..2}; do run "games$part" "$OUT/games" "$part"; done
fi

failed=0
for i in "${!pids[@]}"; do
    wait "${pids[$i]}" || failed=1
    cat "$OUT/${names[$i]}.txt"
done
exit $failed
