#include <stdint.h>

/* Race: 0/1 knapsack with a one-dimensional table of 3000 entries (12 KB),
 * swept from the top for every item: two streams, one offset by the weight. */
#define ITEMS 12
#define CAPACITY 3000

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t best[CAPACITY + 1];
uint32_t weight[ITEMS], value[ITEMS];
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
        weight[i] = 20 + (next_random() & 255);
        value[i] = 10 + (next_random() & 1023);
    }
    for (uint32_t c = 0; c <= CAPACITY; c++) best[c] = 0;
    for (uint32_t i = 0; i < ITEMS; i++)
        for (uint32_t c = CAPACITY; c >= weight[i]; c--) {
            uint32_t with = best[c - weight[i]] + value[i];
            if (with > best[c]) best[c] = with;
        }
    uint32_t mix = 0;
    for (uint32_t c = 0; c <= CAPACITY; c += 7) mix = mix * 3 + best[c];
    result[0] = best[CAPACITY];
    result[1] = best[CAPACITY / 2];
    result[2] = mix;
    result[3] = best[CAPACITY / 10];
    return 0;
}
