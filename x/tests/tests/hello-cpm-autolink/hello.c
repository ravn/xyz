/* Minimal CP/M-3 program that pulls in libc (puts) so the link must
 * resolve _puts from the auto-probed runtime.  Used only to exercise the
 * driver's automatic runtime linking; see run.sh / README.md. */
#include <stdio.h>

int main(void)
{
    puts("Hello, CP/M world!");
    return 0;
}
