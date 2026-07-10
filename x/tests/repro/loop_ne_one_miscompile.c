// Minimal reproducer for the `x != 1` / `x == 1` loop-guard miscompile.
//
// Symptom: a loop whose exit test compares a non-boolean int against the
// constant 1 (e.g. `while (r != 1)`) is miscompiled at -Os/-O2/-Of.  The
// guard is emitted as a plain truthiness test of the counter (`ld a,hi;
// or a,lo; jr nz`) — i.e. it behaves like `while (r != 0)`, with the
// constant 1 dropped.  For `down_to_one(7)` the loop therefore exits on the
// first iteration and returns 7 instead of 1.  Correct at -O0.
//
// Any constant >= 2 (e.g. `r != 2`) is fine: those use the proper
// `ld hl,#K; or a; sbc hl,de; jr z` compare-with-constant idiom.  Only the
// constant 1 is affected, because an IR pass folds `x != 1`/`x == 1` into a
// generic truthiness branch as if x were already a 0/1 boolean.
//
// Build:  xcc --platform=emu --oformat=binary this.c -o a.bin
// Run:    xemu --run --load-bin a.bin --emu-stdio --max-steps 5000000
//
// Expected:  ne1=1 eq1=1 do1=1 ne2=2   (all correct)
// Actual:    ne1=7 eq1=7 do1=6 ne2=2   (the != 1 / == 1 forms are wrong)
//
// The `volatile` seed keeps the arguments out of reach of constant folding;
// without it the whole computation is folded to the right answer and the
// bug is masked.  Note also that a `(r == 1)` check placed *after* the loop
// is unreliable as an oracle: the optimizer folds it to `true` from the
// loop's exit-condition invariant while codegen leaves r == 7 — so this
// test prints the raw returned counter value instead.
#include <stdio.h>

volatile int seed = 7;

// while (r != 1): reset-to-one loop, the shape used by fannkuchredux.
int down_to_one(int r) {
    while (r != 1) { r -= 1; }
    return r;
}

// for (; r == 1 is the continue side) — same defect via `== 1`.
int for_until_one(int r) {
    for (; r != 1; r -= 1) { /* spin */ }
    return r;
}

// do/while variant of the same guard.
int do_until_one(int r) {
    do { r -= 1; } while (r != 1);
    return r;
}

// Positive control: constant 2 uses the correct compare-with-constant path.
int down_to_two(int r) {
    while (r != 2) { r -= 1; }
    return r;
}

int main(void) {
    printf("ne1=%d eq1=%d do1=%d ne2=%d (exp 1 1 1 2)\n",
           down_to_one(seed), for_until_one(seed),
           do_until_one(seed), down_to_two(seed));
    return 0;
}
