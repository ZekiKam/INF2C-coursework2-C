#include <stdint.h>

/* Race: union-find over 8192 elements (16 KB of parents and sizes) with
 * path halving: chains of parent pointers at random places. */
#define ELEMENTS 8192
#define UNIONS 3500
#define FINDS 3500

uint32_t seed = 20261006;
uint32_t result[4];
uint16_t parent[ELEMENTS], size[ELEMENTS];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static uint32_t find(uint32_t x)
{
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < ELEMENTS; i++) {
        parent[i] = (uint16_t)i;
        size[i] = 1;
    }
    uint32_t merges = 0;
    for (uint32_t u = 0; u < UNIONS; u++) {
        uint32_t a = find(next_random() & (ELEMENTS - 1)), b = find(next_random() & (ELEMENTS - 1));
        if (a == b) continue;
        if (size[a] < size[b]) {
            uint32_t t = a;
            a = b;
            b = t;
        }
        parent[b] = (uint16_t)a;
        size[a] = (uint16_t)(size[a] + size[b]);
        merges++;
    }
    uint32_t same = 0, mix = 0;
    for (uint32_t f = 0; f < FINDS; f++) {
        uint32_t a = find(next_random() & (ELEMENTS - 1)), b = find(next_random() & (ELEMENTS - 1));
        same += a == b;
        mix = mix * 5 + a;
    }
    uint32_t biggest = 0;
    for (uint32_t i = 0; i < ELEMENTS; i++)
        if (parent[i] == i && size[i] > biggest) biggest = size[i];
    result[0] = merges;
    result[1] = same;
    result[2] = mix;
    result[3] = biggest;
    return 0;
}
