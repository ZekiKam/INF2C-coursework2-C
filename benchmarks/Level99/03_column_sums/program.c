#include <stdint.h>

/* Race: column sums of a 96x96 matrix (36 KB): each step jumps a whole row,
 * so nearby addresses are not used together. */
#define N 96
#define ROUNDS 6

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t m[N][N];
uint32_t column[N];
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
    for (uint32_t r = 0; r < N; r++)
        for (uint32_t c = 0; c < N; c++) m[r][c] = next_random() >> 12;
    uint32_t trace = 0;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t c = 0; c < N; c++) {
            uint32_t s = 0;
            for (uint32_t r = 0; r < N; r++) s += m[r][c];
            column[c] = s;
        }
        /* Feed the sums back so every round depends on the last. */
        for (uint32_t r = 0; r < N; r++) m[r][(r + round) % N] ^= column[r] & 0xff;
        trace += column[round % N];
    }
    uint32_t mix = 0;
    for (uint32_t c = 0; c < N; c++) mix = mix * 31 + column[c];
    result[0] = trace;
    result[1] = mix;
    result[2] = m[N - 1][N - 1];
    result[3] = column[0];
    return 0;
}
