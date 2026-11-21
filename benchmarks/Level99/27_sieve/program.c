#include <stdint.h>

/* Race: the sieve of Eratosthenes over 24000 bytes: each prime strikes out
 * its multiples with a stride of its own size. */
#define LIMIT 24000

uint32_t seed = 20261006;
uint32_t result[4];
uint8_t composite[LIMIT];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

int main(void)
{
    state = seed | 1;
    /* The seed decides which numbers are left out of the sieve. */
    uint32_t skip = 2 + (next_random() & 7);
    for (uint32_t i = 0; i < LIMIT; i++) composite[i] = 0;
    for (uint32_t p = 2; p * p < LIMIT; p++) {
        if (composite[p]) continue;
        for (uint32_t m = p * p; m < LIMIT; m += p) composite[m] = 1;
    }
    uint32_t count = 0, sum = 0, last = 0, twins = 0, multiple = skip;
    for (uint32_t n = 2; n < LIMIT; n++) {
        while (multiple < n) multiple += skip; /* the next multiple of skip */
        if (composite[n] || n == multiple) continue;
        count++;
        sum += n;
        if (last && n - last == 2) twins++;
        last = n;
    }
    result[0] = count;
    result[1] = sum;
    result[2] = last;
    result[3] = twins;
    return 0;
}
