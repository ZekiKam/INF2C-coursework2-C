#include <stdint.h>

/* Race: LZ77 match finding with hash chains, as in zlib: a 3-byte hash finds
 * the most recent earlier positions (head, 8 KB), each links to the one
 * before it (prev, 6 KB), and candidates are compared byte by byte. */
#define LENGTH 3072
#define HASHES 4096
#define CHAIN 4
#define LONGEST 16
#define NONE 0xffff

uint32_t seed = 20261006;
uint32_t result[4];
uint8_t data[LENGTH];
uint16_t head[HASHES], prev[LENGTH];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static uint32_t hash3(uint32_t i)
{
    return ((uint32_t)data[i] * 506832829u ^ (uint32_t)data[i + 1] * 2654435761u ^ data[i + 2]) >> 20;
}

int main(void)
{
    state = seed | 1;
    /* Text with repeats: copy earlier stretches now and then. */
    for (uint32_t i = 0; i < LENGTH; i++) {
        uint32_t r = next_random();
        if (i > 64 && (r & 7) < 3) data[i] = data[i - 1 - ((r >> 8) & 63)];
        else data[i] = (uint8_t)('a' + ((r >> 16) & 15));
    }
    for (uint32_t h = 0; h < HASHES; h++) head[h] = NONE;
    uint32_t tokens = 0, literals = 0, matched = 0, mix = 0;
    uint32_t i = 0;
    while (i + 3 <= LENGTH) {
        uint32_t h = hash3(i), best = 0, offset = 0, steps = 0;
        for (uint32_t c = head[h]; c != NONE && steps < CHAIN; c = prev[c], steps++) {
            uint32_t n = 0;
            while (n < LONGEST && i + n < LENGTH && data[c + n] == data[i + n]) n++;
            if (n > best) {
                best = n;
                offset = i - c;
            }
        }
        uint32_t advance = best >= 3 ? best : 1;
        for (uint32_t k = 0; k < advance && i + 3 <= LENGTH; k++, i++) {
            uint32_t g = hash3(i);
            prev[i] = head[g];
            head[g] = (uint16_t)i;
        }
        tokens++;
        if (best >= 3) {
            matched += best;
            mix = mix * 7 + offset * 64 + best;
        } else {
            literals++;
            mix = mix * 7 + data[i - 1];
        }
    }
    result[0] = tokens;
    result[1] = literals;
    result[2] = matched;
    result[3] = mix;
    return 0;
}
