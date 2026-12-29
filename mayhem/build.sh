#!/usr/bin/env bash
#
# mayhem/build.sh — fixed-containers is header-only: each harness is compiled directly against
# include/ (so the library code instantiated in the harness is sanitized), plus the project's own
# gtest suite (every upstream test target) built with its normal CMake flags for mayhem/test.sh.
# Offline: gtest/benchmark come from apt, magic_enum from /opt/toolchains/deps (see Dockerfile).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
MAGIC_ENUM=/opt/toolchains/deps/magic-enum-0.9.7
OUT=/mayhem
TARGETS="fuzz_raw_view fuzz_fixed_bitset fuzz_fixed_string fuzz_fixed_vector fuzz_fixed_map fuzz_fixed_unordered fuzz_fixed_deque fuzz_enum"
CXXFLAGS_H="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -std=c++20 -I$SRC/include -I$SRC/mayhem -I$MAGIC_ENUM/include"

# Support objects: leak sanitizer off at build time, LLVM's run-once driver compiled as C.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o /tmp/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o /tmp/standalone_main.o

build_one() {
  t="$1"
  # shellcheck disable=SC2086
  $CXX $CXXFLAGS_H $LIB_FUZZING_ENGINE "mayhem/$t.cpp" /tmp/lsan_off.o -o "$OUT/$t"
  # shellcheck disable=SC2086
  $CXX $CXXFLAGS_H "mayhem/$t.cpp" /tmp/standalone_main.o /tmp/lsan_off.o -o "$OUT/$t-standalone"
}
export -f build_one
export CXXFLAGS_H OUT
printf '%s\n' $TARGETS | xargs -P "$MAYHEM_JOBS" -I{} bash -c 'build_one {}'

# Project's own tests (normal flags; upstream's CMake adds ASan/UBSan itself under clang).
cmake -S . -B build/tests -G Ninja -DBUILD_TESTS=ON -DCMAKE_PREFIX_PATH="$MAGIC_ENUM" \
  -DCMAKE_CXX_FLAGS="-Wno-error $COVERAGE_FLAGS"
cmake --build build/tests -j"$MAYHEM_JOBS" 
