#include <stdint.h>

/* Race: follow one long chain through a random cycle of 8192 nodes. Each
 * address is known only when the previous load returns: pure latency. */
#define NODES 8192
#define STEPS 16000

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
    /* Sattolo's shuffle: one cycle through every node. */
    for (uint32_t i = 0; i < NODES; i++) next[i] = (uint16_t)i;
    for (uint32_t i = NODES - 1; i > 0; i--) {
        uint32_t j = below(i);
        uint16_t t = next[i];
        next[i] = next[j];
        next[j] = t;
    }
    for (uint32_t i = 0; i < NODES; i++) weight[i] = (uint16_t)next_random();
    uint32_t at = 0, sum = 0, mix = 0;
    for (uint32_t s = 0; s < STEPS; s++) {
        at = next[at];
        sum += weight[at];
        mix = (mix << 5 | mix >> 27) ^ at;
    }
    result[0] = at;
    result[1] = sum;
    result[2] = mix;
    result[3] = next[0];
    return 0;
}
