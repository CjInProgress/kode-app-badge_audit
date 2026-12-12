#!/bin/sh
# The app's pure part, the security table, the random-UID check and the
# session's history, compiled and run on the host. No ESP-IDF: test/stub has
# the one SDK type the history uses.
#
# The tests are assert()s, so NDEBUG is undone whatever the environment sets.
# BA_CFLAGS adds flags, e.g. -fsanitize=address,undefined.
set -e
cd "$(dirname "$0")"
out="${TMPDIR:-/tmp}/badge_audit_tests"
mkdir -p "$out"
flags="-std=c11 -Wall -Wextra -Werror -Wconversion -Wshadow -UNDEBUG ${BA_CFLAGS:-} -I../main -Istub"
cc $flags test_class.c ../main/badge_class.c -o "$out/class"
cc $flags test_log.c ../main/badge_log.c ../main/badge_class.c -o "$out/log"
"$out/class"
"$out/log"
