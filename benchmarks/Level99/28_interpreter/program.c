#include <stdint.h>

/* Race: a register-machine interpreter. The bytecode program walks a 8 KB
 * data array twice; every bytecode instruction also costs a dispatch
 * through a jump table. */
#define WORDS 2048

enum { LI, ADD, ADDI, MUL, XOR, SHR, LOAD, STORE, BLT, BNE, JMP, HALT };
#define I(op, a, b, c) ((uint32_t)(op) << 24 | (uint32_t)(a) << 16 | (uint32_t)(b) << 8 | (uint32_t)(c))

/* r1 = WORDS, r3 = 31; for pass in 0..1: for i in 0..WORDS-1:
 *   r4 = data[i]; r2 = r2 * 31 + r4; data[i] = r4 ^ (r2 >> 7) */
static const uint32_t program[] = {
    I(LI, 1, 8, 0),       /* 0: r1 = 8 << 8 = 2048 */
    I(LI, 3, 0, 31),      /* 1: r3 = 31 */
    I(LI, 5, 0, 0),       /* 2: r5 = pass */
    I(LI, 6, 0, 2),       /* 3: r6 = passes */
    I(LI, 0, 0, 0),       /* 4: r0 = i */
    I(LOAD, 4, 0, 0),     /* 5: r4 = data[r0] */
    I(MUL, 2, 2, 3),      /* 6: r2 *= 31 */
    I(ADD, 2, 2, 4),      /* 7: r2 += r4 */
    I(SHR, 7, 2, 7),      /* 8: r7 = r2 >> 7 */
    I(XOR, 7, 7, 4),      /* 9: r7 ^= r4 */
    I(STORE, 7, 0, 0),    /* 10: data[r0] = r7 */
    I(ADDI, 0, 0, 1),     /* 11: r0 += 1 */
    I(BLT, 0, 1, 5),      /* 12: if r0 < r1 goto 5 */
    I(ADDI, 5, 5, 1),     /* 13: r5 += 1 */
    I(BNE, 5, 6, 4),      /* 14: if r5 != r6 goto 4 */
    I(HALT, 0, 0, 0),
};

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t data[WORDS];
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
    for (uint32_t i = 0; i < WORDS; i++) data[i] = next_random();
    uint32_t r[8] = {0, 0, 0, 0, 0, 0, 0, 0}, pc = 0, executed = 0;
    for (;;) {
        uint32_t word = program[pc++], a = (word >> 16) & 0xff, b = (word >> 8) & 0xff, c = word & 0xff;
        executed++;
        switch (word >> 24) {
        case LI: r[a] = b << 8 | c; break;
        case ADD: r[a] = r[b] + r[c]; break;
        case ADDI: r[a] = r[b] + c; break;
        case MUL: r[a] = r[b] * r[c]; break;
        case XOR: r[a] = r[b] ^ r[c]; break;
        case SHR: r[a] = r[b] >> c; break;
        case LOAD: r[a] = data[r[b] & (WORDS - 1)]; break;
        case STORE: data[r[b] & (WORDS - 1)] = r[a]; break;
        case BLT: if (r[a] < r[b]) pc = c; break;
        case BNE: if (r[a] != r[b]) pc = c; break;
        case JMP: pc = a; break;
        default: goto done;
        }
    }
done:
    result[0] = r[2];
    result[1] = data[0];
    result[2] = data[WORDS - 1];
    result[3] = executed;
    return 0;
}
