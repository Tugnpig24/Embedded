#!/bin/sh
# Test giao thuc tren may tinh (khong can ESP32 / Arduino). Chay: sh run_test.sh
cd "$(dirname "$0")" || exit 1
BIN=$(mktemp) || exit 1
${CXX:-c++} -std=c++11 -Wall -Wextra -o "$BIN" test_proto.cpp ../gw_proto.cpp && "$BIN"; rc=$?
rm -f "$BIN"; exit $rc
