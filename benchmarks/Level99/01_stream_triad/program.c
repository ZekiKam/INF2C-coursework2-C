#include <stdint.h>

/* Race: streaming triads over three 8 KB arrays. Purely sequential, so the
 * memory latency can be hidden by fetching ahead. */
#define N 2048
#define PASSES 11

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t a[N], b[N], c[N];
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
    for (uint32_t i = 0; i < N; i++) {
        b[i] = next_random();
        c[i] = next_random() >> 8;
    }
    uint32_t k = (seed >> 3) | 1;
    for (uint32_t pass = 0; pass < PASSES; pass++) {
        for (uint32_t i = 0; i < N; i++) a[i] = b[i] + k * c[i];
        for (uint32_t i = 0; i < N; i++) b[i] = a[i] ^ (c[(i + pass) & (N - 1)] >> 1);
        k = k * 5 + 1;
    }
    uint32_t sum = 0, mix = 0;
    for (uint32_t i = 0; i < N; i++) {
        sum += a[i];
        mix = (mix << 1 | mix >> 31) ^ b[i];
    }
    result[0] = sum;
    result[1] = mix;
    result[2] = a[N - 1];
    result[3] = k;
    return 0;
}
