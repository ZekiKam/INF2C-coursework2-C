#include <stdint.h>

/* Race: 24 different routines take turns, so the code being run keeps
 * changing (about 3 KB of instructions): fetching instructions in time
 * matters as much as fetching data. */
#define ROUNDS 620

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t table[64];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

#define ROUTINE(name, a, b, c)                                   \
    static uint32_t name(uint32_t x)                             \
    {                                                            \
        for (uint32_t i = 0; i < 3; i++) {                       \
            x = x * (a) + table[(x >> (b)) & 63];                \
            x ^= x >> (c);                                       \
        }                                                        \
        return x;                                                \
    }

ROUTINE(r0, 3u, 1, 7)    ROUTINE(r1, 5u, 2, 9)    ROUTINE(r2, 7u, 3, 11)   ROUTINE(r3, 9u, 4, 13)
ROUTINE(r4, 11u, 5, 15)  ROUTINE(r5, 13u, 6, 17)  ROUTINE(r6, 15u, 7, 19)  ROUTINE(r7, 17u, 8, 21)
ROUTINE(r8, 19u, 9, 6)   ROUTINE(r9, 21u, 10, 8)  ROUTINE(r10, 23u, 11, 10) ROUTINE(r11, 25u, 12, 12)
ROUTINE(r12, 27u, 13, 14) ROUTINE(r13, 29u, 14, 16) ROUTINE(r14, 31u, 15, 18) ROUTINE(r15, 33u, 16, 20)
ROUTINE(r16, 35u, 17, 5) ROUTINE(r17, 37u, 18, 7) ROUTINE(r18, 39u, 19, 9) ROUTINE(r19, 41u, 20, 11)
ROUTINE(r20, 43u, 21, 13) ROUTINE(r21, 45u, 22, 15) ROUTINE(r22, 47u, 23, 17) ROUTINE(r23, 49u, 24, 19)

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < 64; i++) table[i] = next_random();
    uint32_t x = seed, mix = 0;
    for (uint32_t round = 0; round < ROUNDS; round++) {
        x = r0(x); x = r13(x); x = r5(x); x = r18(x); x = r2(x); x = r21(x);
        x = r8(x); x = r15(x); x = r11(x); x = r3(x); x = r22(x); x = r7(x);
        x = r16(x); x = r1(x); x = r19(x); x = r10(x); x = r6(x); x = r23(x);
        x = r12(x); x = r4(x); x = r17(x); x = r9(x); x = r14(x); x = r20(x);
        mix = mix * 3 + (x & 0xffff);
        table[round & 63] ^= x;
    }
    result[0] = x;
    result[1] = mix;
    result[2] = table[0];
    result[3] = table[63];
    return 0;
}
