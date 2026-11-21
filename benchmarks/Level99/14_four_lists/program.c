#include <stdint.h>

/* Race: four independent walks through the same random cycle, taking turns.
 * Each walk is a latency chain, but the four can overlap in memory. */
#define NODES 8192
#define STEPS 5500   /* per walk */

uint32_t seed = 20261006;
uint32_t result[4];
uint16_t next[NODES], weight[NODES];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

/* A random number below n, without a divide instruction. */
static uint32_t below(uint32_t n)
{
    return (uint32_t)(((uint64_t)next_random() * n) >> 32);
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < NODES; i++) next[i] = (uint16_t)i;
    for (uint32_t i = NODES - 1; i > 0; i--) {
        uint32_t j = below(i);
        uint16_t t = next[i];
        next[i] = next[j];
        next[j] = t;
    }
    for (uint32_t i = 0; i < NODES; i++) weight[i] = (uint16_t)next_random();
    uint32_t a = 0, b = NODES / 4, c = NODES / 2, d = 3 * NODES / 4;
    uint32_t sa = 0, sb = 0, sc = 0, sd = 0;
    for (uint32_t s = 0; s < STEPS; s++) {
        a = next[a];
        sa += weight[a];
        b = next[b];
        sb ^= weight[b];
        c = next[c];
        sc += weight[c] * 3;
        d = next[d];
        sd = sd * 7 + weight[d];
    }
    result[0] = a | b << 16;
    result[1] = c | d << 16;
    result[2] = sa + sb;
    result[3] = sc ^ sd;
    return 0;
}
