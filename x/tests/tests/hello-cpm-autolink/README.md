# hello-cpm-autolink — regression test for ravn/xyz#1

Builds a libc-using CP/M-3 `.COM` through the driver's **automatic** runtime
linking (`xcc hello.c --platform=cpm3 --oformat=binary`, with no explicit
`--sdcc-runtime`/`-B` and no manual crt0+lib list) and asserts a non-empty
`.COM` is produced.

## What it catches

On macOS the auto-link build fails with:

```
xld: error: unresolved symbol '_puts' referenced in module '1-hello'
```

### Root cause (verified)

`xld` finds the runtime lib dir by first locating its own executable
(`resolve_process_executable()` in `x/src/xld/src/runtime.cpp`). On
non-Windows that reads `/proc/self/exe`, which is Linux-only. On macOS the
read fails, the function returns `std::nullopt`,
`find_default_sdcc_runtime_dir()` is never called, and `apply_sdcc_runtime()`
returns early — so **no** crt0/libc/libruntime/libcpm3 is linked. `_puts` is
merely the first unresolved symbol of the entire missing runtime.

Supplying the runtime dir explicitly (`--sdcc-runtime <lib dir>`), which
bypasses the self-location probe, links cleanly — proving the archives and
link order are fine and the fault is purely host self-location.

## Red/green

* Before a portable self-location fix → RED on macOS, GREEN on Linux.
* After the fix → GREEN on every host.

## Running

```
XCC=/path/to/bin/x/bin/xcc ./run.sh
```

The test is **allowed to fail**: on a host where auto-link is broken it prints
a `KNOWN-FAIL` line referencing the issue and exits 0, documenting the bug
without breaking CI. Set `STRICT=1` to turn it into a hard gate once the fix
lands.

This directory is a **testcase only** — it contains no fix.
