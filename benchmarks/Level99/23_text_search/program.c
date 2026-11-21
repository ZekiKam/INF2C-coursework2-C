#include <stdint.h>

/* Race: count four patterns in 8 KB of text by direct comparison: one
 * sequential sweep per pattern over the whole text. */
#define LENGTH 8192
#define PATTERNS 4

uint32_t seed = 20261006;
uint32_t result[4];
uint8_t text[LENGTH];
const char *const patterns[PATTERNS] = {"abba", "cab", "baca", "acca"};
const uint32_t lengths[PATTERNS] = {4, 3, 4, 4};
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
    for (uint32_t i = 0; i < LENGTH; i++) text[i] = (uint8_t)('a' + (next_random() >> 30) % 3);
    for (uint32_t p = 0; p < PATTERNS; p++) {
        const char *pattern = patterns[p];
        uint32_t m = lengths[p], found = 0;
        for (uint32_t i = 0; i + m <= LENGTH; i++) {
            if (text[i] != (uint8_t)pattern[0]) continue;
            uint32_t j = 1;
            while (j < m && text[i + j] == (uint8_t)pattern[j]) j++;
            if (j == m) found++;
        }
        result[p] = found;
    }
    return 0;
}
