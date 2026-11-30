#!/usr/bin/env bash
#
# mayhem/test.sh — run the behavioral self-test that mayhem/build.sh built.
# Upstream ships no tests; mayhem/harness/selftest.cpp drives the firmware's real network
# handlers (websocket, /api/message, /api/schedule, /api/config, MQTT, Art-Net) with known
# requests and asserts the resulting device state and responses.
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

EXPECTED=19
runner="$SRC/mayhem/build/selftest"
if [ ! -x "$runner" ]; then
  echo "test.sh: $runner missing — mayhem/build.sh must build it" >&2
  emit_ctrf selftest 0 "$EXPECTED"
  exit 1
fi

out=$("$runner" 2>&1); rc=$?
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out" || true)
failed=$(grep -c '^FAIL ' <<<"$out" || true)
# a self-test that stopped early (crash, exit) counts the checks it never ran as failed
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
grep -q "^SUMMARY $passed " <<<"$out" || { [ "$failed" -gt 0 ] || failed=1; }
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1
emit_ctrf selftest "$passed" "$failed"
