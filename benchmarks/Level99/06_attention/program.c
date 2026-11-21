#include <stdint.h>

/* Race: one head of transformer attention, O = softmax(Q K^T / 16) V, in
 * fixed point. Every query row reads all of K and V again, so keeping them
 * close (or fetching them in time) is what matters: the problem that
 * FlashAttention-style tiling solves. */
#define L 28   /* tokens */
#define D 24   /* dimensions per head */

uint32_t seed = 20261006;
uint32_t result[4];
int16_t q[L][D], k[L][D], v[L][D], o[L][D];
int32_t score[L][L];
uint32_t weight[L];
uint32_t exp_table[64];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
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
    for (uint32_t i = 0; i < L; i++)
        for (uint32_t d = 0; d < D; d++) {
            q[i][d] = (int16_t)((int32_t)(next_random() & 127) - 64);
            k[i][d] = (int16_t)((int32_t)(next_random() & 127) - 64);
            v[i][d] = (int16_t)((int32_t)(next_random() & 127) - 64);
        }
    exp_table[0] = 65536; /* exp(-x/8) in 16.16 fixed point */
    for (uint32_t x = 1; x < 64; x++) exp_table[x] = exp_table[x - 1] * 57835u >> 16;

    for (uint32_t i = 0; i < L; i++) {
        int32_t best = -0x7fffffff;
        for (uint32_t j = 0; j < L; j++) {
            int32_t s = 0;
            for (uint32_t d = 0; d < D; d++) s += q[i][d] * k[j][d];
            score[i][j] = s >> 4;
            if (score[i][j] > best) best = score[i][j];
        }
        uint32_t total = 0;
        for (uint32_t j = 0; j < L; j++) {
            uint32_t gap = (uint32_t)(best - score[i][j]);
            weight[j] = exp_table[gap > 63 ? 63 : gap];
            total += weight[j];
        }
        for (uint32_t d = 0; d < D; d++) {
            int32_t acc = 0;
            for (uint32_t j = 0; j < L; j++) acc += (int32_t)(weight[j] >> 6) * v[j][d];
            o[i][d] = (int16_t)divide(acc, total >> 6);
        }
    }
    uint32_t mix = 0, diagonal = 0;
    for (uint32_t i = 0; i < L; i++)
        for (uint32_t d = 0; d < D; d++) mix = mix * 31 + (uint16_t)o[i][d];
    for (uint32_t i = 0; i < L; i++) diagonal += (uint32_t)score[i][i];
    result[0] = mix;
    result[1] = diagonal;
    result[2] = (uint16_t)o[0][0] | (uint32_t)(uint16_t)o[L - 1][D - 1] << 16;
    result[3] = exp_table[63];
    return 0;
}
