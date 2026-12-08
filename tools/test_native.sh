#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ARDUINOJSON_INCLUDE:?Informe a pasta src dos headers ArduinoJson 7.4.2}"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for name in generic_reader_test generic_core_test config_validation_test remote_update_test; do
  g++ -std=c++17 -Wall -Wextra -Wno-misleading-indentation -DMODULE_ROLE=4 -I"$ARDUINOJSON_INCLUDE" -ITests/reader_stubs "Tests/$name.cpp" -o "$work/$name"
  "$work/$name"
done
node Web/test-generic.cjs

node Web/test-generic-device.cjs
