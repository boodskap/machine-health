#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -O2 -Wall -Wextra tests/test_vibration_math.cpp -o "$out/math"
"$out/math"
g++ -std=c++11 -O2 -Wall -Wextra tests/test_machine_watch.cpp -o "$out/watch"
"$out/watch"
# The sketch itself, with stand-ins for the board, the chips and sensor_node.h
cd firmware/machine_health
cp machine_health.ino machine_watch.h vibration_math.h iis3dwb.h config.h sensor_link.h "$out"
cd ../..
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -O2 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
