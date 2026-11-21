#include <stdint.h>

/* Race: recursive quicksort (median of three) of 3600 words: partitions scan
 * inwards from both ends, and the recursion uses the stack. */
#define COUNT 3600

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t v[COUNT];
uint32_t deepest;
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static void quicksort(int32_t low, int32_t high, uint32_t depth)
{
    if (depth > deepest) deepest = depth;
    while (high - low > 0) {
        int32_t mid = low + (high - low) / 2;
        uint32_t x = v[low], y = v[mid], z = v[high];
        uint32_t pivot = x < y ? (y < z ? y : (x < z ? z : x)) : (x < z ? x : (y < z ? z : y));
        int32_t i = low, j = high;
        while (i <= j) {
            while (v[i] < pivot) i++;
            while (v[j] > pivot) j--;
            if (i <= j) {
                uint32_t t = v[i];
                v[i] = v[j];
                v[j] = t;
                i++;
                j--;
            }
        }
        /* Recurse on the smaller side, loop on the larger. */
        if (j - low < high - i) {
            quicksort(low, j, depth + 1);
            low = i;
        } else {
            quicksort(i, high, depth + 1);
            high = j;
        }
    }
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < COUNT; i++) v[i] = next_random() >> (i & 7);
    quicksort(0, COUNT - 1, 1);
    uint32_t mix = 0;
    for (uint32_t i = 0; i < COUNT; i++) mix = mix * 33 + v[i];
    result[0] = v[0];
    result[1] = v[COUNT - 1];
    result[2] = mix;
    result[3] = deepest;
    return 0;
}
