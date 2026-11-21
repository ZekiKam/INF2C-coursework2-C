#include <stdint.h>

/* Race: a 64 Kbit Bloom filter (8 KB) with three hashes per key: each insert
 * or query touches three unrelated words. */
#define WORDS 2048
#define INSERTS 2500
#define QUERIES 6000

uint32_t seed = 20261006;
uint32_t result[4];
uint32_t bits[WORDS];
static uint32_t state;

static uint32_t next_random(void)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

static uint32_t hash(uint32_t key, uint32_t salt)
{
    uint32_t h = key * 2654435761u + salt;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return h & (WORDS * 32 - 1);
}

int main(void)
{
    state = seed | 1;
    for (uint32_t i = 0; i < INSERTS; i++) {
        uint32_t key = next_random();
        for (uint32_t salt = 0; salt < 3; salt++) {
            uint32_t h = hash(key, salt * 0x9e3779b9u);
            bits[h >> 5] |= 1u << (h & 31);
        }
    }
    uint32_t maybe = 0, mix = 0;
    for (uint32_t i = 0; i < QUERIES; i++) {
        uint32_t key = next_random() ^ (i & 1 ? 0 : 0x5a5a5a5au), present = 1;
        for (uint32_t salt = 0; salt < 3 && present; salt++) {
            uint32_t h = hash(key, salt * 0x9e3779b9u);
            present = (bits[h >> 5] >> (h & 31)) & 1u;
        }
        maybe += present;
        mix = mix * 3 + present;
    }
    uint32_t set = 0;
    for (uint32_t w = 0; w < WORDS; w++)
        for (uint32_t v = bits[w]; v != 0; v &= v - 1) set++;
    result[0] = maybe;
    result[1] = mix;
    result[2] = set;
    result[3] = bits[WORDS - 1];
    return 0;
}
