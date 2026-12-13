#!/usr/bin/env bash
# mayhem/test.sh — RUN upstream's unit tests the way upstream's CI does
# (of.yml "Tests (ctest)": ctest over every tests/<group>/<project> that
# mayhem/build.sh registered with -DOF_BUILD_TESTS=ON; nothing is compiled
# here). Each ofxUnitTests suite asserts values with ofxTestEq, logs
# "<passed>/<total> tests passed" (or "<failed>/<total> tests failed") and exits
# with the number of failures. A suite counts as passed only if ctest reports it
# Passed AND its log reports all of its tests passed; a missing summary line is
# a failure. gl/glRenderSmokeTest needs a GL window: without a display it logs
# "no GL window ... skip" and exits 0 (upstream runs it under xvfb-run), so that
# case is reported as skipped, not passed. io/loadImage's two internet
# downloads are skipped the same way when there is no network (see below).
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

BUILD="$SRC/mayhem/build-tests"
EXPECTED=26   # tests/<group>/<project> registered for linux64 (android/ios/emscripten/gles skipped)
if [ ! -f "$BUILD/CTestTestfile.cmake" ]; then
  echo "MISSING $BUILD/CTestTestfile.cmake (build.sh should have built the tests)" >&2
  emit_ctrf "cmake-ctest" 0 1; exit 1
fi
log=$(ctest --test-dir "$BUILD" -V --timeout 300 2>&1); rc=$?
printf '%s\n' "$log" | grep -E '^ *[0-9]+/[0-9]+ Test +#' || true

passed=0; failed=0; skipped=0; seen=0
while IFS= read -r res; do
  num=$(printf '%s' "$res" | sed -E 's/^ *[0-9]+\/[0-9]+ Test +#([0-9]+):.*/\1/')
  name=$(printf '%s' "$res" | sed -E 's/^ *[0-9]+\/[0-9]+ Test +#[0-9]+: ([^ ]+) .*/\1/')
  seen=$((seen + 1))
  out=$(printf '%s\n' "$log" | grep -E "^$num: " || true)
  ok=0; case "$res" in *" Passed "*|*" Passed") ok=1 ;; esac
  if [ "$name" = "gl/glRenderSmokeTest" ] && [ "$ok" -eq 1 ] && printf '%s' "$out" | grep -q 'no GL window'; then
    echo "SKIP $name (no display)"; skipped=$((skipped + 1)); continue
  fi
  line=$(printf '%s\n' "$out" | grep -Eo '[0-9]+/[0-9]+ tests (passed|failed)' | tail -1)
  total=$(printf '%s' "$line" | sed -E 's#^[0-9]+/([0-9]+).*#\1#')
  # io/loadImage's "load from http"/"load from https" cases fetch from the
  # internet; this oracle runs offline (--network none), so when exactly those
  # two fail because no connection could be made (status -1), they are skipped
  # and the two local-file loads must still pass.
  if [ "$name" = "io/loadImage" ] && [ "$line" = "2/4 tests failed" ] \
     && [ "$(printf '%s\n' "$out" | grep -Ec 'https? resp status=-1 ')" = 2 ] \
     && [ "$(printf '%s\n' "$out" | grep -Ec 'load from https? failed')" = 2 ] \
     && [ "$(printf '%s\n' "$out" | grep -Ec ' failed')" = 3 ]; then
    echo "PASS $name (2/2 local loads passed; 2 http(s) loads skipped: no network)"
    passed=$((passed + 2)); skipped=$((skipped + 2)); continue
  fi
  if [ "$name" = "gl/glRenderSmokeTest" ] && [ "$ok" -eq 1 ]; then
    echo "PASS $name (rendered)"; passed=$((passed + 1))
  elif [ "$ok" -eq 1 ] && [ -n "$line" ] && [ "${line##* }" = passed ] && [ "${line%%/*}" = "$total" ] && [ "$total" -gt 0 ]; then
    echo "PASS $name ($line)"; passed=$((passed + total))
  else
    echo "FAIL $name (summary='${line}')"
    printf '%s\n' "$out" | grep -Ei 'failed|error' | head -20
    if [ -n "$total" ] && [ "${total:-0}" -gt 0 ] && [ "${line##* }" = failed ]; then
      failed=$((failed + ${line%%/*})); passed=$((passed + total - ${line%%/*}))
    else
      failed=$((failed + 1))
    fi
  fi
done < <(printf '%s\n' "$log" | grep -E '^ *[0-9]+/[0-9]+ Test +#')
if [ "$seen" -ne "$EXPECTED" ]; then
  echo "ctest ran $seen tests, expected $EXPECTED (rc=$rc)" >&2
  if [ "$seen" -lt "$EXPECTED" ]; then failed=$((failed + EXPECTED - seen)); else failed=$((failed + 1)); fi
fi
emit_ctrf "cmake-ctest" "$passed" "$failed" "$skipped"
