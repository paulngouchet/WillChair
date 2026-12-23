#!/bin/sh
# Compiles each sketch for this computer with the fake board and tests its stops. Needs c++, no Arduino
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# sketch, kind, 1 when it has the actuator
test_sketch() {
  echo "$1"
  c++ -std=c++11 -Wall -Itests/fake -IArmSafety -DSKETCH="\"../$1\"" $2 -DACTUATOR=$3 tests/test_sketch.cpp ArmSafety/ArmSafety.cpp -o "$out/test"
  "$out/test"
}
test_sketch second_deliverable/second_deliverable.ino -DFINAL 1
test_sketch FixedDistance_final/FixedDistance_final.ino -DFIXED 1
test_sketch Old_code/EC463_1/EC463_1.ino -DMANUAL 0
test_sketch Old_code/motor_final/motor_final.ino -DMANUAL 0
test_sketch Old_code/EC463_1button/EC463_1button.ino "-DMANUAL -DBUTTONS" 0
test_sketch Old_code/complex/complex.ino -DCLICKS 0
test_sketch Old_code/complex_new/complex_new.ino "-DCLICKS -DBUTTONS" 0
test_sketch Old_code/complex_windows/complex_windows.ino -DWINDOWS 0
test_sketch Old_code/motorEncoder/motorEncoder.ino -DCALIBRATE 0
