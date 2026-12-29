#!/usr/bin/env bash
#
# mayhem/test.sh — RUN upstream's gtest suites (every test target registered with ctest, built by mayhem/build.sh into build/tests) and
# map gtest's own summary lines to CTRF. A binary that prints no gtest summary (crashed, or neutered
# to exit(0)) counts as a failure, so a no-op program cannot pass.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Enumerate upstream's registered tests (add_test per target) instead of hard-coding a list.
TESTS="$(ctest --test-dir build/tests -N | sed -n 's/^ *Test *#[0-9]*: //p')"
# Skipped, not gtest suites: fixed_map_perf_test is a google-benchmark perf program and
# struct_decomposition_codegen is a code generator; neither prints a gtest summary.
TESTS="$(echo "$TESTS" | grep -vx -e fixed_map_perf_test -e struct_decomposition_codegen)"
[ -n "$TESTS" ] || { echo "no tests registered in build/tests" >&2; exit 1; }
ntargets=$(echo "$TESTS" | wc -l); echo "running $ntargets gtest targets"
passed=0; failed=0; skipped=0
for t in $TESTS; do
  bin="build/tests/$t"
  if [ ! -x "$bin" ]; then echo "missing test runner $bin (build.sh bug)" >&2; failed=$((failed+1)); continue; fi
  out="$("$bin" 2>&1)"; rc=$?
  echo "$out" | tail -n 5
  p=$(echo "$out" | sed -n 's/^\[  PASSED  \] \([0-9]*\) test.*/\1/p' | tail -n1)
  s=$(echo "$out" | sed -n 's/^\[  SKIPPED \] \([0-9]*\) test.*/\1/p' | head -n1)
  f=$(echo "$out" | sed -n 's/^\[  FAILED  \] \([0-9]*\) test.*/\1/p' | head -n1)
  if [ -z "$p" ]; then
    echo "no gtest summary from $t (rc=$rc)" >&2; failed=$((failed+1)); continue
  fi
  passed=$((passed+p)); skipped=$((skipped+${s:-0})); failed=$((failed+${f:-0}))
  if [ "$rc" -ne 0 ] && [ -z "$f" ]; then failed=$((failed+1)); fi
done
emit_ctrf "gtest" "$passed" "$failed" "$skipped"
