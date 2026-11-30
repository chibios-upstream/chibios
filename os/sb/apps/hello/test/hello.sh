#!/bin/sh

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$test_dir/../../common/test/testlib.sh"

if [ "$#" -ne 1 ]; then
  sbtest_fail "usage: $0 <hello-executable>"
fi

case $1 in
/*) hello_exe=$1 ;;
*)  hello_exe=$(pwd)/$1 ;;
esac

output=$("$hello_exe" one "two words")
expected=$(printf 'Hello from a sandbox!\n  %s\n  one\n  two words' \
           "$hello_exe")
sbtest_equals "$output" "$expected" "unexpected greeting or arguments"
sbtest_not_contains "$output" "$(printf '\r')" "text output contains CR"

echo "hello behavioral checks passed"
