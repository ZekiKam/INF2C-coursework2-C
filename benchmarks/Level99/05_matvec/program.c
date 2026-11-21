#include <stdint.h>

/* Race: alternating y = A x (along rows) and x = A^T y (down columns) with
 * a 72x72 matrix (20 KB). */
#define N 72
#define ROUNDS 4

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t a[N][N];
uint32_t x[N], y[N];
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
        for (uint32_t c = 0; c < N; c++) a[r][c] = next_random() & 0x3ff;
    for (uint32_t i = 0; i < N; i++) x[i] = next_random() & 0xff;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t r = 0; r < N; r++) {
            uint32_t s = 0;
            for (uint32_t c = 0; c < N; c++) s += a[r][c] * x[c];
            y[r] = s >> 10;
        }
        for (uint32_t c = 0; c < N; c++) {
            uint32_t s = 0;
            for (uint32_t r = 0; r < N; r++) s += a[r][c] * y[r];
            x[c] = (s >> 12) & 0xffff;
        }
    }
    uint32_t sx = 0, sy = 0;
    for (uint32_t i = 0; i < N; i++) {
        sx = sx * 7 + x[i];
        sy += y[i];
    }
    result[0] = sx;
    result[1] = sy;
    result[2] = x[0];
    result[3] = y[N - 1];
    return 0;
}
