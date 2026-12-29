#!/bin/sh
# Builds and runs the PC tests. Needs only gcc.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
flags="-std=c11 -Wall -Wextra -Werror -ICore/Inc"
gcc $flags tests/test_speed_pi.c Core/Src/speed_pi.c -lm -o "$out/unit"
gcc $flags tests/test_speed_pi_loop.c Core/Src/speed_pi.c -lm -o "$out/loop"
"$out/unit"
"$out/loop"
