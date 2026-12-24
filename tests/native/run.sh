#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -f -- "$work/test"; rmdir -- "$work"' EXIT
for test in affine prepair_check orbits basis modular shifts residual coverage moves layers differences growth five tail packing nogoods archive lemmas; do
  "${CXX:-g++}" -std=c++17 -I native ${CXXFLAGS:--O2} "tests/native/$test.cpp" -o "$work/test"
  "$work/test"
done
