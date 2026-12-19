#!/bin/bash
# Runs the satellite on every tests/*.txt and compares its output with the matching .expected file.
# Usage:  bash run_tests.sh [path-to-satellite]      (default ./satellite)
satellite="${1:-./satellite}"
here="$(cd "$(dirname "$0")" && pwd)"
if [ ! -x "$satellite" ]; then
    echo "cannot run $satellite - build it first, or give its path as an argument"
    exit 2
fi
passed=0
failed=0
for input in "$here"/tests/*.txt; do
    name="$(basename "$input" .txt)"
    if "$satellite" "$input" | diff -q - "$here/tests/$name.expected" > /dev/null; then
        echo "PASS  $name"
        passed=$((passed + 1))
    else
        echo "FAIL  $name   (first differences below: < program, > expected)"
        "$satellite" "$input" | diff - "$here/tests/$name.expected" | head -6
        failed=$((failed + 1))
    fi
done
echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
