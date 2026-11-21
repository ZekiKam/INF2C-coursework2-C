#include <stdint.h>

/* Race: repeated 64x64 transposes between two 16 KB matrices: one side is
 * read along rows while the other is written down columns. */
#define N 64
#define ROUNDS 6

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t a[N][N], b[N][N];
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
        for (uint32_t c = 0; c < N; c++) a[r][c] = next_random();
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t r = 0; r < N; r++)
            for (uint32_t c = 0; c < N; c++) b[c][r] = a[r][c] + r;
        for (uint32_t r = 0; r < N; r++)
            for (uint32_t c = 0; c < N; c++) a[r][c] = b[r][c] ^ (c << round);
    }
    uint32_t diagonal = 0, mix = 0;
    for (uint32_t i = 0; i < N; i++) diagonal += a[i][i];
    for (uint32_t r = 0; r < N; r++) mix = mix * 33 + a[r][N - 1 - r];
    result[0] = diagonal;
    result[1] = mix;
    result[2] = a[1][2];
    result[3] = b[2][1];
    return 0;
}
