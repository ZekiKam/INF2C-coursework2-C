#include <stdint.h>

/* Race: 2600 binary searches in a sorted 32 KB array: each search jumps
 * halfway, then a quarter, ... so successive loads are far apart. */
#define COUNT 8192
#define SEARCHES 2600

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t sorted[COUNT];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

/* A random number below n, without a divide instruction. */
static uint32_t below(uint32_t n)
{
    return (uint32_t)(((uint64_t)next_random() * n) >> 32);
}

int main(void)
{
    state = seed | 1;
    uint32_t v = 0;
    for (uint32_t i = 0; i < COUNT; i++) {
        v += 1 + (next_random() & 255);
        sorted[i] = v;
    }
    uint32_t found = 0, positions = 0, probes = 0, top = v;
    for (uint32_t s = 0; s < SEARCHES; s++) {
        uint32_t want = below(top + 1), low = 0, high = COUNT;
        while (low < high) {
            uint32_t mid = (low + high) >> 1;
            probes++;
            if (sorted[mid] < want) low = mid + 1;
            else high = mid;
        }
        if (low < COUNT && sorted[low] == want) {
            found++;
            positions += low;
        }
    }
    result[0] = found;
    result[1] = positions;
    result[2] = probes;
    result[3] = top;
    return 0;
}
