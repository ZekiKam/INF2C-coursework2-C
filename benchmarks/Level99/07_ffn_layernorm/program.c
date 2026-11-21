#include <stdint.h>

/* Race: the feed-forward half of a transformer block in fixed point,
 * y = LayerNorm(x + W2 * act(W1 * x)), for every token. The two weight
 * matrices (9 KB) are streamed in full for each token. */
#define T 8       /* tokens */
#define D 24      /* model width */
#define H 96      /* hidden width (4 * D) */

uint32_t seed = 20261006;
uint32_t result[4];
int16_t x[T][D], y[T][D];
int16_t w1[H][D], w2[D][H];
int32_t hidden[H];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static uint32_t isqrt(uint32_t n)
{
    uint32_t root = 0, bit = 1u << 30;
    while (bit > n) bit >>= 2;
    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

/* Signed division by a positive divisor without a divide instruction. */
static int32_t divide(int32_t n, uint32_t d)
{
    uint32_t a = n < 0 ? (uint32_t)-n : (uint32_t)n, quotient = 0, remainder = 0;
    for (int32_t bit = 31; bit >= 0; bit--) {
        remainder = remainder << 1 | ((a >> bit) & 1);
        if (remainder >= d) {
            remainder -= d;
            quotient |= 1u << bit;
        }
    }
    return n < 0 ? -(int32_t)quotient : (int32_t)quotient;
}

int main(void)
{
    state = seed | 1;
    for (uint32_t t = 0; t < T; t++)
        for (uint32_t d = 0; d < D; d++) x[t][d] = (int16_t)((int32_t)(next_random() & 255) - 128);
    for (uint32_t h = 0; h < H; h++)
        for (uint32_t d = 0; d < D; d++) w1[h][d] = (int16_t)((int32_t)(next_random() & 63) - 32);
    for (uint32_t d = 0; d < D; d++)
        for (uint32_t h = 0; h < H; h++) w2[d][h] = (int16_t)((int32_t)(next_random() & 63) - 32);

    for (uint32_t t = 0; t < T; t++) {
        for (uint32_t h = 0; h < H; h++) {
            int32_t s = 0;
            for (uint32_t d = 0; d < D; d++) s += w1[h][d] * x[t][d];
            s >>= 6;
            hidden[h] = s > 0 ? s * s >> 8 : 0; /* squared ReLU */
        }
        int32_t z[D], mean = 0;
        for (uint32_t d = 0; d < D; d++) {
            int32_t s = 0;
            for (uint32_t h = 0; h < H; h++) s += w2[d][h] * hidden[h];
            z[d] = x[t][d] + (s >> 10); /* residual */
            mean += z[d];
        }
        mean = divide(mean, D);
        uint32_t variance = 0;
        for (uint32_t d = 0; d < D; d++) {
            int32_t c = z[d] - mean;
            variance += (uint32_t)(c * c);
        }
        uint32_t deviation = isqrt(variance / D) + 1;
        for (uint32_t d = 0; d < D; d++) y[t][d] = (int16_t)divide((z[d] - mean) * 64, deviation);
    }
    uint32_t mix = 0, sum = 0;
    for (uint32_t t = 0; t < T; t++)
        for (uint32_t d = 0; d < D; d++) {
            mix = mix * 31 + (uint16_t)y[t][d];
            sum += (uint32_t)(y[t][d] * y[t][d]);
        }
    result[0] = mix;
    result[1] = sum;
    result[2] = (uint16_t)y[0][0] | (uint32_t)(uint16_t)y[T - 1][D - 1] << 16;
    result[3] = (uint32_t)hidden[H - 1];
    return 0;
}
