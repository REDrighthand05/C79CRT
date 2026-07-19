#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 201112L)
#error "C79CRT requires a conforming C11 compiler."
#endif

_Static_assert(CHAR_BIT == 8, "C79CRT requires 8-bit bytes.");
_Static_assert(sizeof(uint8_t) == 1U, "uint8_t must occupy one byte.");
_Static_assert(sizeof(uint32_t) == 4U, "uint32_t must occupy four bytes.");

int main(void)
{
    (void)puts("PASS: C11 environment contract");
    return 0;
}
