#!/bin/sh

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$test_dir/../../common/test/testlib.sh"

if [ "$#" -ne 1 ]; then
  sbtest_fail "usage: $0 <crash-executable>"
fi

case $1 in
/*) crash_exe=$1 ;;
*)  crash_exe=$(pwd)/$1 ;;
esac

# No core files from the expected crashes.
ulimit -c 0

# Runs the command in a subshell, so the shell message about the signal
# goes to /dev/null too, and prints its exit status.
status_of() {
  status=0
  ( "$@" ) >/dev/null 2>&1 || status=$?
  echo "$status"
}

for kind in "" null sys undef; do
  if [ -n "$kind" ]; then
    status=$(status_of "$crash_exe" "$kind")
  else
    status=$(status_of "$crash_exe")
  fi
  if [ "$status" -le 128 ]; then
    sbtest_fail "crash '$kind' was not terminated by a signal ($status)"
  fi
done

output=$( ( "$crash_exe" undef ) 2>/dev/null || true)
sbtest_contains "$output" "crash: executing an undefined instruction" \
  "announcement is missing"

if [ "$(status_of "$crash_exe" bad)" -ne 2 ]; then
  sbtest_fail "unknown kind did not return 2"
fi
if [ "$(status_of "$crash_exe" null extra)" -ne 2 ]; then
  sbtest_fail "extra operand did not return 2"
fi

echo "crash behavioral checks passed"
