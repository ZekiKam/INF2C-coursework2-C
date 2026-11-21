#include <stdint.h>

/* Race: a histogram with 4096 counters (8 KB): scattered increments, each a
 * read-modify-write of an unpredictable counter. */
#define BINS 4096
#define ITEMS 24000

uint32_t seed = 20261006;
uint32_t result[4];
uint16_t bins[BINS];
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
    for (uint32_t i = 0; i < ITEMS; i++) {
        uint32_t r = next_random();
        /* Skewed: low bins are hit more often. */
        uint32_t bin = (r & 0x8000) ? (r >> 4) & (BINS - 1) : (r >> 4) & 255;
        bins[bin]++;
    }
    uint32_t largest = 0, where = 0, mix = 0, empty = 0;
    for (uint32_t b = 0; b < BINS; b++) {
        if (bins[b] > largest) {
            largest = bins[b];
            where = b;
        }
        if (bins[b] == 0) empty++;
        mix = mix * 33 + bins[b];
    }
    result[0] = largest;
    result[1] = where;
    result[2] = mix;
    result[3] = empty;
    return 0;
}
