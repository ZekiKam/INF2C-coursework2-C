#include <stdint.h>

uint32_t result[2] = {0, 0};
uint32_t token = 0;

int main(void)
{
    uint32_t fib_a = 0, fib_b = 1, squares = 0, odd = 0;
    /* The interrupt may arrive at any point in this loop. Every local
     * value must be exactly as it was when the handler returns. */
    // @interrupt external token_entry
    for (uint32_t i = 1; i <= 12; i++) {
        uint32_t next = fib_a + fib_b;
        fib_a = fib_b;
        fib_b = next;
        squares += i * i;
        if (i & 1) odd += i;
    }
    // @interrupt end
    result[0] = fib_b + squares;
    result[1] = odd * 1000 + token;
    return 0;
}
