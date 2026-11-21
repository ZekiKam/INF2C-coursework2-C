#include <stdint.h>

/* Race: one 32 KB array in four phases with different behaviour each round:
 * a sequential sweep, random read-modify-writes, a data-dependent chain of
 * jumps, and a large-stride walk. No single trick serves all four. */
#define WORDS 8192
#define ROUNDS 2

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t data[WORDS];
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
    for (uint32_t i = 0; i < WORDS; i++) data[i] = next_random();
    uint32_t sum = 0, chain = 0, stride = 0, at = 0;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t i = 0; i < WORDS; i++) sum += data[i] >> 4;                 /* sweep */
        for (uint32_t i = 0; i < 6000; i++) data[next_random() & (WORDS - 1)] += i; /* random */
        for (uint32_t i = 0; i < 6000; i++) {                                       /* chain */
            at = (at + data[at]) & (WORDS - 1);
            chain ^= at;
        }
        for (uint32_t start = 0; start < 64; start++)                               /* stride */
            for (uint32_t i = start; i < WORDS; i += 64) stride = stride * 3 + (data[i] & 0xff);
    }
    result[0] = sum;
    result[1] = chain;
    result[2] = stride;
    result[3] = at;
    return 0;
}
