#include <stdint.h>

/* Race: sparse matrix times vector in CSR form (about 24 KB of matrix):
 * x is read through the column indices, so its accesses are scattered. */
#define ROWS 512
#define MAX_NONZERO 6200
#define ROUNDS 6

uint32_t seed = 20261006;
uint32_t result[4];
uint16_t row_start[ROWS + 1], column[MAX_NONZERO];
int16_t value[MAX_NONZERO];
int32_t x[ROWS], y[ROWS];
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
    uint32_t n = 0;
    for (uint32_t r = 0; r < ROWS; r++) {
        row_start[r] = (uint16_t)n;
        uint32_t count = 6 + (next_random() & 7);
        for (uint32_t k = 0; k < count && n < MAX_NONZERO; k++) {
            column[n] = (uint16_t)(next_random() & (ROWS - 1));
            value[n] = (int16_t)((int32_t)(next_random() & 31) - 16);
            n++;
        }
    }
    row_start[ROWS] = (uint16_t)n;
    for (uint32_t i = 0; i < ROWS; i++) x[i] = (int32_t)(next_random() & 1023) - 512;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t r = 0; r < ROWS; r++) {
            int32_t s = 0;
            for (uint32_t k = row_start[r]; k < row_start[r + 1]; k++) s += value[k] * x[column[k]];
            y[r] = s;
        }
        for (uint32_t i = 0; i < ROWS; i++) x[i] = (y[i] >> 4) + (int32_t)(i & 7);
    }
    uint32_t mix = 0, sum = 0;
    for (uint32_t i = 0; i < ROWS; i++) {
        mix = mix * 31 + (uint32_t)y[i];
        sum += (uint32_t)x[i];
    }
    result[0] = mix;
    result[1] = sum;
    result[2] = n;
    result[3] = (uint32_t)y[0];
    return 0;
}
