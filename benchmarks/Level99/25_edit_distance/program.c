#include <stdint.h>

/* Race: edit distance between two strings of 140 letters, keeping two
 * rows of the table: the rows are swept again and again. */
#define A 140
#define B 140

uint32_t seed = 20261006;
uint32_t result[4];
uint8_t a[A], b[B];
uint16_t previous[B + 1], current[B + 1];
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
    for (uint32_t i = 0; i < A; i++) a[i] = (uint8_t)('a' + (next_random() >> 30));
    for (uint32_t j = 0; j < B; j++) b[j] = (uint8_t)('a' + (next_random() >> 30));
    for (uint32_t j = 0; j <= B; j++) previous[j] = (uint16_t)j;
    uint32_t diagonal_sum = 0;
    for (uint32_t i = 1; i <= A; i++) {
        current[0] = (uint16_t)i;
        for (uint32_t j = 1; j <= B; j++) {
            uint32_t cost = a[i - 1] == b[j - 1] ? 0 : 1;
            uint32_t d = previous[j - 1] + cost;
            if (previous[j] + 1u < d) d = previous[j] + 1u;
            if (current[j - 1] + 1u < d) d = current[j - 1] + 1u;
            current[j] = (uint16_t)d;
        }
        for (uint32_t j = 0; j <= B; j++) previous[j] = current[j];
        if (i <= B) diagonal_sum += previous[i];
    }
    uint32_t mix = 0;
    for (uint32_t j = 0; j <= B; j++) mix = mix * 5 + previous[j];
    result[0] = previous[B];
    result[1] = diagonal_sum;
    result[2] = mix;
    result[3] = a[0] | b[0] << 8;
    return 0;
}
