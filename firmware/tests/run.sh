#!/bin/sh
# Builds and runs the PC tests. Needs gcc, and python3 with cantools.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
flags="-std=c11 -Wall -Wextra -Werror -ICore/Inc"
gcc $flags tests/test_speed_pi.c Core/Src/speed_pi.c -lm -o "$out/unit"
gcc $flags tests/test_speed_pi_loop.c Core/Src/speed_pi.c -lm -o "$out/loop"
gcc $flags tests/test_actuator.c Core/Src/actuator.c Core/Src/speed_pi.c -o "$out/actuator"
gcc $flags tests/can_frame.c -o "$out/can_frame"
"$out/unit"
"$out/loop"
"$out/actuator"
"$out/can_frame" > "$out/frames.txt"
python3 tests/test_dbc.py < "$out/frames.txt"
