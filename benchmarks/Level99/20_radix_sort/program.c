#include <stdint.h>

/* Race: least-significant-digit radix sort (8 bits per pass) of 4096 words:
 * counting is sequential, but the scatter writes go to 256 moving places. */
#define COUNT 4096

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t a[COUNT], b[COUNT];
uint32_t count[256];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static void radix_sort(void)
{
    for (uint32_t shift = 0; shift < 32; shift += 8) {
        for (uint32_t d = 0; d < 256; d++) count[d] = 0;
        for (uint32_t i = 0; i < COUNT; i++) count[(a[i] >> shift) & 255]++;
        uint32_t total = 0;
        for (uint32_t d = 0; d < 256; d++) {
            uint32_t c = count[d];
            count[d] = total;
            total += c;
        }
        for (uint32_t i = 0; i < COUNT; i++) b[count[(a[i] >> shift) & 255]++] = a[i];
        for (uint32_t i = 0; i < COUNT; i++) a[i] = b[i];
    }
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < COUNT; i++) a[i] = next_random();
    uint32_t mix = 0;
    radix_sort();
    for (uint32_t i = 0; i < COUNT; i += 3) mix = mix * 31 + a[i];
    result[0] = a[0];
    result[1] = a[COUNT - 1];
    result[2] = mix;
    result[3] = count[255];
    return 0;
}
