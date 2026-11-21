#include <stdint.h>

/* Race: a binary search tree of 2000 nodes (16 KB) built from random keys,
 * then 1500 lookups. Each step down the tree waits for the node above. */
#define NODES 2000
#define LOOKUPS 1500
#define NONE 0xffff

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t key[NODES], value[NODES];
uint16_t left[NODES], right[NODES];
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
    uint32_t base = state, height = 0;
    for (uint32_t n = 0; n < NODES; n++) {
        key[n] = next_random();
        value[n] = n * 7;
        left[n] = right[n] = NONE;
        if (n == 0) continue;
        uint32_t at = 0, depth = 1;
        for (;;) {
            uint16_t *child = key[n] < key[at] ? &left[at] : &right[at];
            if (*child == NONE) {
                *child = (uint16_t)n;
                break;
            }
            at = *child;
            depth++;
        }
        if (depth > height) height = depth;
    }
    state = base;
    uint32_t found = 0, total = 0, steps = 0;
    for (uint32_t i = 0; i < LOOKUPS; i++) {
        uint32_t want = (i & 1) ? next_random() : next_random() ^ 0x10001u;
        uint32_t at = 0;
        while (at != NONE) {
            steps++;
            if (key[at] == want) {
                found++;
                total += value[at];
                break;
            }
            at = want < key[at] ? left[at] : right[at];
        }
    }
    result[0] = found;
    result[1] = total;
    result[2] = steps;
    result[3] = height;
    return 0;
}
