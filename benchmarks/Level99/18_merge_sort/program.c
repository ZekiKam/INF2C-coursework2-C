#include <stdint.h>

/* Race: bottom-up merge sort of 3072 words, ping-ponging between two 12 KB
 * buffers: two sequential read streams and one write stream per merge. */
#define COUNT 3072

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t a[COUNT], b[COUNT];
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
    for (uint32_t i = 0; i < COUNT; i++) a[i] = next_random();
    uint32_t *from = a, *to = b;
    for (uint32_t width = 1; width < COUNT; width *= 2) {
        for (uint32_t low = 0; low < COUNT; low += 2 * width) {
            uint32_t mid = low + width < COUNT ? low + width : COUNT;
            uint32_t high = low + 2 * width < COUNT ? low + 2 * width : COUNT;
            uint32_t i = low, j = mid, k = low;
            while (i < mid && j < high) to[k++] = from[i] <= from[j] ? from[i++] : from[j++];
            while (i < mid) to[k++] = from[i++];
            while (j < high) to[k++] = from[j++];
        }
        uint32_t *t = from;
        from = to;
        to = t;
    }
    uint32_t mix = 0, ordered = 1;
    for (uint32_t i = 0; i < COUNT; i++) {
        mix = mix * 31 + from[i];
        if (i > 0 && from[i - 1] > from[i]) ordered = 0;
    }
    result[0] = from[0];
    result[1] = from[COUNT - 1];
    result[2] = mix;
    result[3] = ordered;
    return 0;
}
