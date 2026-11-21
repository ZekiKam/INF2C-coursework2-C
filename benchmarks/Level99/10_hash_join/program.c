#include <stdint.h>

/* Race: build an open-addressing hash table (32 KB), then probe it. Probe
 * positions are pseudo-random, and runs of collisions are followed in order. */
#define SLOTS 4096
#define BUILD 2600
#define PROBES 9000

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t keys[SLOTS], values[SLOTS];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static uint32_t slot_of(uint32_t key)
{
    return (key * 2654435761u) >> 20; /* 12 bits */
}

int main(void)
{
    state = seed | 1;
    uint32_t base = state;
    for (uint32_t i = 0; i < BUILD; i++) {
        uint32_t key = (next_random() | 1u), s = slot_of(key);
        while (keys[s] != 0 && keys[s] != key) s = (s + 1) & (SLOTS - 1);
        keys[s] = key;
        values[s] = i;
    }
    state = base; /* replay the build keys, mixed with absent ones */
    uint32_t hits = 0, total = 0, steps = 0;
    for (uint32_t i = 0; i < PROBES; i++) {
        uint32_t key = (i % 3 == 2) ? (next_random() & ~1u) : (next_random() | 1u);
        uint32_t s = slot_of(key);
        while (keys[s] != 0) {
            steps++;
            if (keys[s] == key) {
                hits++;
                total += values[s];
                break;
            }
            s = (s + 1) & (SLOTS - 1);
        }
    }
    result[0] = hits;
    result[1] = total;
    result[2] = steps;
    result[3] = keys[SLOTS / 2];
    return 0;
}
