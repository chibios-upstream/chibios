#!/bin/sh

# Builds and runs the host tests of the BLE libraries. Every directory next to
# this script that has a check.mk is one test, "make check" builds it in
# BUILDDIR and runs it. Arguments select tests by name.

set -eu

test_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir=$(mktemp -d)

trap 'rm -rf "$build_dir"' EXIT HUP INT TERM

if [ "$#" -eq 0 ]; then
  set -- $(cd "$test_dir" && ls -d */check.mk | sed 's:/check.mk::')
fi

if [ "$#" -eq 0 ]; then
  echo "No BLE tests found" >&2
  exit 1
fi

# The path of the root is relative to the directory of the test. An absolute one
# could have a space, which make does not allow in a file name.
for name in "$@"; do
  mkdir "$build_dir/$name"
  make --no-print-directory -s -C "$test_dir/$name" -f check.mk \
    CHIBIOS=../../../.. BUILDDIR="$build_dir/$name" CC="${CC:-cc}" check
done
