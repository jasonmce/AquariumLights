#!/usr/bin/env bash
set -euo pipefail
sketch_dir=$(cd "$(dirname "$0")/.." && pwd)
test_binary=$(mktemp /tmp/aquarium-effects-test.XXXXXX)
trap 'rm -f "$test_binary"' EXIT
"${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -g -fsanitize=address,undefined \
  -I"$sketch_dir/tests/stubs" -I"$sketch_dir" \
  "$sketch_dir/tests/test_effects.cpp" "$sketch_dir/LightEffects.cpp" \
  "$sketch_dir/TransitionController.cpp" "$sketch_dir/AquariumLightController.cpp" \
  -o "$test_binary"
"$test_binary"
"${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -g -fsanitize=address,undefined \
  -I"$sketch_dir/tests/stubs" -I"$sketch_dir" \
  "$sketch_dir/tests/test_peripherals.cpp" "$sketch_dir/WaterTemperatureSensor.cpp" \
  "$sketch_dir/AquariumDisplay.cpp" -o "$test_binary"
"$test_binary"
