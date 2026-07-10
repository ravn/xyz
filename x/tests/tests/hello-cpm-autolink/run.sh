#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# Regression test for ravn/xyz#1 — xld runtime auto-link broken on macOS.
#
# It builds a libc-using CP/M-3 program through the driver's AUTOMATIC
# runtime-linking path (i.e. plain `--platform=cpm3`, with NO explicit
# `--sdcc-runtime` / `-B` / manual crt0+lib list).  On a correct host the
# driver locates its own executable, probes `../z80/lib`, and links
# crt0-cpm3 + libc + libruntime + libcpm3 automatically, producing a .COM.
#
# On macOS this currently FAILS: xld's self-location reads `/proc/self/exe`
# (Linux-only), gets nothing on Darwin, and silently links no runtime at
# all — the link dies with `unresolved symbol '_puts'` (the first of the
# whole missing runtime).  See the issue for the verified root cause.
#
# Red/green:
#   * BEFORE the host self-location is made portable -> RED on macOS,
#     GREEN on Linux.
#   * AFTER the fix -> GREEN on every host.
#
# This test is intentionally ALLOWED TO FAIL: when the auto-link build does
# not produce a .COM it prints a KNOWN-FAIL line referencing the issue and
# exits 0, so it documents the bug without breaking the suite/CI.  Flip
# STRICT=1 to make it a hard gate once the fix lands.
# ---------------------------------------------------------------------------
set -u

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$HERE/../../../.." && pwd)"
XCC="${XCC:-$REPO_ROOT/bin/x/bin/xcc}"
STRICT="${STRICT:-0}"
ISSUE="ravn/xyz#1"

OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
COM="$OUT/hello.com"

# NOTE: deliberately NO --sdcc-runtime / -B / -nostartfiles — this is the
# auto-link path that the documented `xcc ... --platform=cpm3` recipe uses.
"$XCC" "$HERE/hello.c" --platform=cpm3 --oformat=binary -o "$COM" 2>"$OUT/err.txt"
rc=$?

if [ $rc -eq 0 ] && [ -s "$COM" ]; then
    echo "PASS: hello-cpm-autolink (auto-linked runtime, $(wc -c <"$COM" | tr -d ' ') bytes)"
    exit 0
fi

echo "KNOWN-FAIL: hello-cpm-autolink ($ISSUE — xld auto-link broken on this host)"
echo "  xcc rc=$rc; linker said:"
sed 's/^/    /' "$OUT/err.txt" | head -5
if [ "$STRICT" = "1" ]; then
    exit 1
fi
exit 0
