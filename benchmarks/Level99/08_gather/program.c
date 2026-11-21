#include <stdint.h>

/* Race: gathers through an index array into a 24 KB table. The next address
 * is known only after its index has been loaded. */
#define TABLE 6144
#define COUNT 4096
#define ROUNDS 10

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t table[TABLE];
uint16_t index_of[COUNT];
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
    for (uint32_t i = 0; i < TABLE; i++) table[i] = next_random();
    for (uint32_t i = 0; i < COUNT; i++) index_of[i] = (uint16_t)(next_random() % TABLE);
    uint32_t sum = 0, mix = 0;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        for (uint32_t i = 0; i < COUNT; i++) {
            uint32_t value = table[index_of[i]];
            sum += value;
            mix = (mix << 3 | mix >> 29) ^ value;
        }
        /* Update a few entries so each round sees different data. */
        for (uint32_t i = round; i < COUNT; i += 64) table[index_of[i]] += sum;
    }
    result[0] = sum;
    result[1] = mix;
    result[2] = table[0];
    result[3] = index_of[COUNT - 1];
    return 0;
}
