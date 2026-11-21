#include <stdint.h>

/* Race: repeated prefix sums over a 32 KB array, alternating direction. */
#define N 8192
#define ROUNDS 3

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t x[N];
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
    for (uint32_t i = 0; i < N; i++) x[i] = next_random() & 0xffff;
    uint32_t peak = 0;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t i = 1; i < N; i++) x[i] += x[i - 1];          /* forwards */
        for (uint32_t i = N - 1; i > 0; i--) x[i - 1] ^= x[i] >> 3; /* backwards */
        if (x[N / 2] > peak) peak = x[N / 2];
    }
    uint32_t sum = 0;
    for (uint32_t i = 0; i < N; i += 7) sum += x[i];
    result[0] = sum;
    result[1] = x[0];
    result[2] = x[N - 1];
    result[3] = peak;
    return 0;
}
