#!/usr/bin/env bash
# Run from any working directory; pass matching OpenRGB source folder if needed.
set -euo pipefail
cd "$(dirname "$0")"
sdk="${1:-OpenRGB-master}"
[[ -f "$sdk/RGBController/RGBControllerInterface.h" ]] || { echo "Provide matching OpenRGB-master source directory."; exit 1; }
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for test in test_*.cpp; do
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -pthread -I"$sdk/RGBController" -I"$sdk/dependencies/json" "$test" -o "$out/${test%.cpp}"
  "$out/${test%.cpp}"
done
